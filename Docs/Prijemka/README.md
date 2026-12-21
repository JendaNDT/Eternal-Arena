# Příliv 0.7 I · list pro zkoušku s lidmi

Prázdné formuláře. Žádné osobní údaje, adresy ani kódy místností se nezaznamenávají. Pro vlastní zkoušku použít kopie. Řádky lze doplnit dalšími koly. Hodnoty, které nelze zjistit, ponechat prázdné. Nula je naměřený výsledek.

## Dva počítače

Na dvou počítačích ve stejné důvěryhodné lokální síti porovnat kontrolní součty sestavy. Začít s nulou botů. V nabídce zvolit **Založit LAN**, na druhém stroji **Připojit se**. Kód pro hosta ukáže Esc. Bez změn pravidel firewallu nebo publikování místnosti.

| Ověření | Hostitel A | Hostitel B |
|---|---|---|
| Jiný kód nedovolí vstup, správný připojí | □ | □ |
| Obě strany vidí stejné týmy, čas, stav vody a skóre | □ | □ |
| Návrat během výstrahy ukáže správný čas a dostupnost B1 | □ | □ |
| Odchod hostitele, návrat do menu a nový zápas | □ | □ |

Výměna hostitele znamená založení nové hry. Zvlášť označit, zda se skutečně podařil návrat v okně výstrahy. Do protokolu uvést režim, počet hráčů, čas kola, případnou chybu a reprodukci.

## Orientace bez zvuku

Otevřít [Orientace.csv](Orientace.csv). Pozvat při běžné zkoušce pět nových hráčů, každého jednou. Spustit **Tise.cmd**, týmy, Cyklus. Bez nápovědy pozorovatele ukázat probíhající výstrahu u jímky. Měřit od zobrazení po vyslovení vlastního týmu a označení správného směru k výjezdu. Zapsat obě odpovědi jako 1 nebo 0 a skutečný čas. Úspěch vyžaduje obě správně v limitu 2,00 s alespoň u čtyř z pěti. Při neúspěchu rozlišit tvar, kontrast, umístění a volbu špatné rampy.

## Páry zápasů

[Kola.csv](Kola.csv) obsahuje 24 připravených kol. V každé dvojici zachovat sestavu, obtížnost a limity. Vyměnit strany mezi koly a obrátit pořadí Sucho a Cyklus mezi páry. A a B označují dvě skupiny lidí. U smíšeného TDM ověřit skutečné rozdělení přidělené serverem. Když výměnu nelze provést, poznamenat to a rozpis doplnit. Zkušené hráče a začátečníky vést odděleně.

1. Za návrat počítat nový život po smrti, vynechat první hromadný start. Podíl úmrtí do 3 sekund vyhodnotit až od 30 návratů za podmínku. Při podílu nad 10 % nebo nárůstu nad 5 procentních bodů proti suchu zkontrolovat výhledy a výběr startu.
2. U fragů z mostu počítat polohu střelce. Čas na W3 sčítat v hráčosekundách. Zapsat úspěšné výběhy R1 a R2 a sebrání B1. Při opakovaném růstu podílu fragů z mostu alespoň o 15 procentních bodů ověřit vliv délky přílivu.
3. Smrt proudem po připsaném zásahu evidovat jako frag. U smrti bez soupeře hlídat podíl proudu přes 15 %. Rozlišit dobrovolný risk, ztracenou orientaci a skutečnou překážku. Při nulovém jmenovateli podíl neuvádět.

O změně mapy rozhodnout až po kontrole opakování. [Přejímací protokol](../Priliv-prevzeti.md) odděluje výsledky automatických zkoušek od tohoto prázdného listu.
