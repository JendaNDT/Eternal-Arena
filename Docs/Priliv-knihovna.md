# Bílý proud · inventář pro opětovné použití

Referenční sestava Příliv 0.7 I, Win64 Development. Identifikátorem je cesta v repozitáři s revizí hry. [Kontrola předání](../Tools/Test-Handoff.py) přidá ke každému souboru velikost a SHA‑256. Vygenerovaný soubor `Manifest.json` obsahuje relativní cesty. Spolu s tímto seznamem a verzovanými zdroji stačí k dohledání předlohy, použití a správné sestavy.

## Původ a hranice přenosu

Uvedené herní díly vznikly pro Eternal Arena v projektu JendaNDT. Tvar, zvuk, materiály a animace jsou vlastní postupy v C++ a HLSL. Výtvarným vodítkem byla schválená studie Bílý proud. Její obrázky nejsou herní textury. Sestavení nepoužívá soukromou galerii, stažený model postavy, cizí zvukové nahrávky, zdrojový Blender ani přenos přes FBX. Engine, jeho fonty a závislosti zůstávají pod původními podmínkami. V distribuci ponechat `NOTICES.txt`. Toto je soupis původu pro projekt, právní posouzení licencí není součástí ověření.

- **Profil** · UE 5.9, modul EternalArena, ProceduralMeshComponent. Všechny níže uvedené rozměry modelu jsou v cm. Herní manifest už má převod `(−100Y, 100X, 100Z)` z metrů. Neprovádět jej podruhé. Vodorovná plocha má normálu +Z.
- **Znovupoužitelná část** · Tvarové funkce, kostra, vstupní data pózy, úchopy, generátory zvuku a matematika materiálů. Přenášet společně s uvedenými hlavičkami. Neobsahují uživatelská data. Jde o zdroje uvnitř modulu, nikoli samostatný instalovatelný plugin.
- **Vazby na Příliv** · Umístění staveb, velikost jímky, průběh přílivu, povrchy kroků, zdrojové body zvuku, výhledy a navigaci určuje tato konkrétní mapa. Při dalším použití dodat nové umístění a testy. Do nového prostoru nepřenášet napevno souřadnice kamer a tras.
- **Detail** · Geometrie se skládá při běhu. Segmentaci a volbu blízké či vzdálené reprezentace určuje příslušná funkce. Neexistují nezávislé LOD nebo skeletální klipy v FBX. Rozměr grafiky nikdy nepřebírá roli kolize.

## Díly a jejich ověření

| Sada a zdroj | Kotva, rozměr a materiál | Příklad a kontrola |
|---|---|---|
| [Základní síť](../Source/EternalArena/PrilivMesh.h), [plášť a barvy](../Source/EternalArena/CurrentMesh.h) | Lokální počátek a báze dílu, rozměry podle parametrů. Alfa vrcholu nese druh povrchu. Zachovat společné pořadí EFinish a čtení v Shell. | Vnější keramika, kov, sklo, pryž a světelné vložky. Kontrolovat pod úhlem i v úrovni očí. |
| [Obložení a velín](../Source/EternalArena/CurrentPlant.h), [sestavení](../Source/EternalArena/Current.cpp) | Střed spodní stěny tělesa, poloměr a počet kroků zaoblení určuje Jacket. Sklo samostatně. Rozměry podle 37 pevných těles manifestu. | Velíny K2, K10, K12. Kryt i plášť respektují obrys. Kontrola průchodu, bočního pohledu, R1 a R2. |
| [Rotor](../Source/EternalArena/CurrentRotor.cpp) | Střed náboje a normála čela. Poloměry 500 a 325. Výšky os 963 a 1 186 nad základnou. Tmavé lopatky, titan, signalizace. | Obě čela turbíny. Otáčí se vizuální část, zásahy řeší pevný objem. |
| [Horizont](../Source/EternalArena/CurrentCoast.cpp), [vodní stopa](../Source/EternalArena/Wake.cpp), [pohled do vody](../Source/EternalArena/TideView.cpp) | Pobřeží je zasazené ve světě. Hladinu tvoří plochy nad obdélníky FBasin. Její 0–300 cm určuje krok kola, ponoření pozice očí. Sky, Ocean a Lagoon mají oddělené materiály. | Ústí, pohled přes W3, příliv a odliv. Test-Tide kontroluje i masku zaplavených předmětů. |
| [Oblek](../Source/EternalArena/CrewSuit.h), [kostra](../Source/EternalArena/CrewRig.h), [animace](../Source/EternalArena/AvatarMotion.cpp), [zobrazení](../Source/EternalArena/CrewView.cpp) | 14 transformací včetně nástroje. Kořen pánve a opory chodidel. Kapsle hráče má r = 42 a poloviční výšku 96, oči 162 nad zemí. Stejná kostra, povrch a znak podle režimu. | Postavy.cmd a Test-Crew. Ověřit přenos mezi životy, zatáčení, oba směry na čtyřech rampách a viditelnost přes kryt. |
| [Zbraně a úchopy](../Source/EternalArena/CurrentEquipment.h), [pohled hráče](../Source/EternalArena/DuelView.cpp) | Lokální osa hlavně +X. Podle Sockets je zadní ruka v (−5, 3,4, −9), první ústí má X podle zbraně 37 / 36,6 / 33,4 / 40. Pro konkrétní režim použít Tip, nikdy neodvozovat zásah z polohy ruky. | Spona, Píst, Hřeben, Vřeteno v ruce, u soupeře a na stojanu. Osm projevů, rychlá a detailní varianta. Test-Gear a Test-Duel. |
| [Předměty](../Source/EternalArena/Supplies.cpp), [stav boje](../Source/EternalArena/Combat.cpp), [HUD](../Source/EternalArena/Instruments.cpp) | Kotva stanoviště na podlaze z dat mapy. Tvar a světlo rozlišují dostupnost. Herní pravidla a prezentace mají samostatný stav. | W1–W5, H1–H4, B1–B3, M1–M4. Ověřit přínos, čas, prázdný kruh, zákaz pod hladinou a obnovu. |
| [Prostorový mix](../Source/EternalArena/PlantAudio.cpp) a [hrany signálů](../Source/EternalArena/SoundEdges.h) | Syntéza 48 kHz, stereo, 6 podkladů a 26 hlasů. Kotvy jsou body ve světě nebo lokální zvuk. Délka a intenzita se řídí druhem události. | Most, stěna turbíny, únik, podvodní pásmo. Historický [protokol F](Priliv-poslech.md). V I byly všechny testy záměrně tiché. |

## Závislosti balení

1. [CurrentBake.cpp](../Source/EternalArena/CurrentBake.cpp) vytváří pět materiálů `M_Current*` z [Noise.hlsl](../Tools/WhiteCurrent/Noise.hlsl) a programů Shell, Glass, Lagoon, Ocean, Sky. [Bake.cpp](../Source/EternalArena/Bake.cpp) obsluhuje M_Alloy, M_Signal a M_Tide. Hotové .uasset jsou v [Content/Art](../Content/Art). Při opakovaném sestavení je nechat na místě.
2. [Mapa](../Content/Maps/L_Priliv.umap) obsahuje manifest geometrie a pohybu. [Import](Import.md) je samostatný zásah při změně dat. Nejprve kopie, potom porovnání s uloženými trasami. Pro běžný build se mapa negeneruje.
3. [Modul](../Source/EternalArena/EternalArena.Build.cs) přibaluje Priliv.json, Priliv.nav.json, Bots.json a Classic.json. Movement.json je vstup pro manifest mapy. Další návrhy map do balíčku nepatří. [Nastavení](../Config/DefaultGame.ini) určuje mapu, složku materiálů, kultury cs a en a IoStore.
4. V [přejímce](Priliv-prevzeti.md) je příkaz pro kontrolu seznamu UFS, zdrojů, spouštěčů a binární shody. Uchovat vždy celou složku Windows.
