# Brána • návrh mapy ze tří hal spojených teleporty

[Plán po verzi 0.3](Plan.md) · [Zásady návrhu map](Zasady-map.md) · [Data návrhu](../Design/Brana.json) · [Arzenál a stojany 0.3](Arsenal.md)

Tři oddělené haly, každá s vlastním charakterem a vlastním hlavním předmětem. Mezi halami nevede žádná chodba, jen tři páry teleportů. Pro 3 až 8 hráčů. Jde o návrh. Žádný nástroj ani kód tato data zatím nečte.

![Celek](Nahledy/Brana-celek.jpg)

![Půdorys](Nahledy/Brana-shora.jpg)

Soubor [Brana-3D.html](Nahledy/Brana-3D.html) je otáčivý model. Stejně barevné brány v něm patří k sobě. Potřebuje připojení k internetu kvůli knihovně three.js. Hra ho nepoužívá.

## Haly

Půdorys 72 × 48 m, strop 16 m. Haly dělí stěny tlusté 4 m. Souřadnice v metrech od severozápadního rohu na východ a na jih.

| Hala | Rozsah x | Charakter | Hlavní předmět |
|---|---|---|---|
| A, sloupová | 0 až 22 | Čtyři sloupy ke stropu | Vřeteno na horní plošině |
| B, otevřená | 26 až 46 | Pódium vysoké 1 m uprostřed | Hřeben na pódiu, brnění 25 nahoře |
| C, členitá | 50 až 72 | Čtyři nízké zdi | Brnění 50 mezi zdmi |

Každá hala má stejná tři patra.

| Patro | Rozsah y | Výška | Jak se tam dostat |
|---|---|---:|---|
| Podlaha | 0 až 30 | 0 | Rampou z ochozu, seskokem shora |
| Ochoz | 30 až 48 | 4 | Rampou z podlahy, teleportem |
| Horní plošina | 0 až 8 | 8 | Jen teleportem. Dolů seskokem |

## Teleporty

| Pár | Horní plošina | Ochoz |
|---|---|---|
| Červený | Hala A | Hala B |
| Žlutý | Hala B | Hala C |
| Modrý | Hala C | Hala A |

Každá hala má dva teleporty, jeden nahoře a jeden na ochozu. Z ochozu se tedy jde na horní plošinu sousední haly a z horní plošiny na ochoz další.

Navržená pravidla:

- Přesun je okamžitý a zachová rychlost. Směr pohledu po výstupu je daný.
- Po výstupu je teleport pro téhož hráče půl sekundy neaktivní.
- Kdo se objeví ve výstupu, vyřadí toho, kdo v něm stojí.
- Střely ani přímé zásahy teleportem neprocházejí.
- Průchod je hlasitý a slyšitelný v obou halách.

## Proč to má bavit

- Hlavní předměty jsou každý v jiné hale. Kdo chce všechny, musí cestovat, a tím opouští to, co právě drží.
- Horní plošina dává výhled na celou halu, ale teleport ústí přímo na ni. Kdo tam stojí s Vřetenem, má vchod za zády.
- Výstup z teleportu je známé místo a dá se hlídat. Vyřazení příchozím hráčem je pojistka, aby se hlídalo z dálky a ne ve výstupu.
- Tři odlišné haly dávají okamžitou orientaci bez mapy.
- Zvuk teleportu funguje jako radar. Kdo poslouchá, ví, kam soupeř zmizel.

## Poznámky k implementaci

- Teleport patří do společného pohybového výpočtu. Polohy jsou pevné, takže klient přesun předpoví stejně jako server.
- Vykreslování ostatních hráčů nesmí přes přesun plynule dojíždět. Poloha se skokem nahradí.
- Kompenzace odezvy pracuje s uloženými polohami a přesun pro ni není zvláštní případ.
- Vyřazení ve výstupu počítá server v kroku přesunu.
- Boti potřebují v grafu tras hrany typu teleport s nulovou délkou.
- Mapa se hodí pro tři a víc hráčů. Ve dvou se soupeři v oddělených halách míjejí.

## Navržené zkoušky

| Scéna | Očekávání |
|---|---|
| Vběhnutí do červeného teleportu na ochozu haly B | Výstup na horní plošině haly A se zachovanou rychlostí |
| Okamžitý návrat do téhož teleportu | Do 0,5 s se nic nestane |
| Příchod do obsazeného výstupu | Stojící hráč vyřazen, bod pro příchozího |
| Střela vypálená do teleportu | Zánik, na druhé straně se neobjeví |
| Přesun při ztrátách a zpoždění sítě | Klient i server se shodnou na poloze po přesunu |
| Cesta k Vřetenu | Na horní plošinu haly A vede jen červený teleport z ochozu haly B |

## K odladění hraním

- Zda se hráči v oddělených halách dost potkávají.
- Hlídání výstupů. Pojistkou je vyřazení příchozím a půlsekundová prodleva.
- Haly jsou v návrhu jednoduché. Každá snese druhou smyčku na podlaze.
