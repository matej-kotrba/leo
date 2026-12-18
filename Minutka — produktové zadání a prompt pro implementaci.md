Vytvoř funkční nativní desktopovou aplikaci s pracovním názvem Minutka. Začni ověřením chování okna na cílových systémech a pokračuj až k sestavitelnému projektu, testům a balení. Tento dokument je celé zadání. Nepředpokládej znalost předchozí konverzace.

## Účel

Chci si před začátkem práce určit, kolik času jí věnuji. Při psaní v editoru nebo čtení v prohlížeči mi má stačit letmý pohled k hornímu okraji obrazovky. Potřebuji poznat, zda mám ještě většinu času, polovinu, nebo už jen chvilku. Minutka mi nikdy nepřeruší psaní. Ani posledních deset sekund nesmí působit naléhavěji než prvních deset.

## Od spuštění k dalšímu úseku

Po spuštění ukaž šest zaoblených buněk ve dvou řadách po třech. Nahoře 5, 10 a 15, dole 30, 45 a 60. Nad nimi stačí „Kolik minut?“. Kliknutí nebo Enter na vybrané buňce ihned spustí odpočet. Šipky přesouvají výběr. Zvýrazni poslední použitou délku, poprvé 15. Nepřidávej vlastní čas, posuvník, úpravu kolečkem ani prodlužování běžícího úseku.

Po startu se výběr promění v plovoucí widget. Po setrvání ukazatele nad ním asi 180 ms rozbal ovládání směrem do obrazovky. Nabídni pauzu nebo pokračování, ukončení úseku, skrytí a nastavení. Ukončení aplikace dej do nabídky. Přechod myší na tlačítka nesmí panel zavřít. Po opuštění celé plochy počkej 300 ms a sbal ho, pokud uvnitř není fokus klávesnice. Ovládání zpřístupni také kliknutím a klávesnicí. Viditelná plocha zachytává kliknutí vždy. Tažení za tělo přesouvá okno, kde to systém umožní. Pouhé najetí nesmí přerušit psaní v jiné aplikaci.

Pauza zmrazí číslo i ukazatel a přidá malou značku pauzy. Pokračování naváže na přesný zbytek. Ruční ukončení vrátí výběr bez zvuku. Poslední minuta je úplně běžná. Při vypršení se na místě widgetu objeví kompaktní tlačítko s kruhovou šipkou a přístupným názvem „Spustit znovu“. Jedním kliknutím spustí stejnou délku. Po najetí nabídni také „Změnit čas“. Nic se nespouští automaticky.

## Skrytí bez zastavení

Navrhni globální zkratku **Ctrl + Alt + M** na Windows a Linuxu, na macOS **Control + Option + M**. Uživatel ji může změnit stiskem nové kombinace, vypnout nebo obnovit výchozí. Registraci ověř, při kolizi zachovej původní funkční kombinaci a nabídni jinou. Ignoruj automatické opakování při držení kláves.

Viditelnost je nezávislá na odpočtu. Skrytý widget nezachytává kliknutí, nezabírá místo a nepozastavuje čas. Při návratu zachovej polohu a aktuální stav bez převzetí fokusu. Při skrytém doběhnutí respektuj nastavení zvuku, okno samo neotvírej a po návratu ukaž restart.

Na Waylandu prověř portál GlobalShortcuts. Pokud systém zkratku nepřijme, nabídni návod k přiřazení příkazu `minutka --toggle` v prostředí uživatele. Vždy umožni návrat opětovným spuštěním aplikace bez vytvoření druhého časovače.

## Vzhled při práci

Všechny vzhledy jsou samostatná plovoucí okna bez rámu. Hned v první verzi nabídni v galerii tři rovnocenné varianty s živými náhledy. Při prvním spuštění předvyber Kruh. Uživatel může vzhled přepnout i během odpočtu. Zapamatuj poslední volbu. **Kapsle** je vodorovná kapsle přibližně 176 × 52 logických pixelů s poloměrem 26. Vlevo je samotné číslo velikosti přibližně 26 px, vpravo deset drobných zaoblených svislých dílků. Bez titulku, jednotky, loga a trvale viditelných tlačítek. Zachovej čitelnost tří číslic i při nejmenší velikosti.

V režimech s číslem zobrazuj zbývající minuty zaokrouhlené nahoru. Při zbytku 24 minut a 59 sekund je na displeji 25, při přesně 24 minutách 24, od 60 sekund až do posledního zlomku sekundy 1. Nulu ukaž teprve při vypršení. Ani dlouhé úseky nepřeváděj na hodiny.

Grafika ukazuje přesný podíl zbývajícího času k celkové délce bez zaokrouhlení na minuty. V Kapsli ubývá od pravého okraje, krajní aktivní dílek se plynule vyprazdňuje shora dolů. U 15minutového úseku po 7 minutách a 30 sekundách tedy vidím 8 a pět plných dílků. Při posledních 30 sekundách vidím 1 a třetinu posledního dílku. Nezrychluj animaci a neměň barvu před koncem.

**Kruh** má průměr přibližně 76 px. Číslo je uprostřed, kolem něj je tenký prstenec s oblými konci. Od dvanácté hodiny po směru hodinových ručiček přibývá prázdná stopa. Při polovině zbývá levý půlkruh. Přepnutí vzhledu zachová čas i zvolenou kotvu.

**Kostky** tvoří čistě grafické plovoucí okno přibližně 132 × 42 px. Deset stejně velkých zaoblených čtverečků ubývá zprava jako u Kapsle. Číslo ani jednotku neukazuj v žádném stavu včetně poslední minuty a konce. Po doběhnutí kostky vystřídá stejná šipka jako u ostatních vzhledů. Pro porovnání všech tří variant umožni v galerii simulovat plný stav, polovinu a posledních 5 % bez zásahu do skutečného času.

## Vizuální styl a nastavení

Inspiruj se hravou geometrií produktů Nothing. Vlastní charakter dej minutce rytmem dílků, kulatými konci a čitelnými číslicemi. Použij Comfortaa Bold s českou diakritikou nebo podobné zaoblené písmo. Ověř licenci pro vložení a přibal její text. Vyhraď číslicím stabilní prostor, aby přechody 100 → 99 a 10 → 9 neposouvaly ukazatel ani okno. Číslo má mít opticky stejnou váhu jako plná část ukazatele.

Výchozí motiv Máta má podklad #E5F4EB, text #203A33, výplň #39816A a prázdnou stopu #C9DED4. Další motivy jsou Meruňka (#FCE8DA, #482F29, #B96143, #EBCDBF) a Šeřík (#EEE9FC, #352D50, #7963BA, #D8CFED). Použij vždy jeden motiv. Ověř čitelnost na světlé i tmavé ploše. Přidej jemný obrys, vynech skleněné efekty, gradienty, výrazný stín a blikání. Pastelové pozadí má přibližně 93 % krytí. Text, symboly a ukazatel zůstávají plně kryté. Pokud průhlednost není dostupná, použij plný pastelový podklad.

V nastavení seskup volby „Vzhled“, „Umístění“ „Zvuk“ a „Zkratka“. Nabídni volbu ukazatele, vzorky motivů, velikosti 80 %, 100 % a 125 %, monitor, horní levý roh, střed nebo pravý roh a přepínač „Vždy nahoře“. Výchozí poloha je vpravo nahoře s odstupem 16 logických pixelů od pracovní oblasti mimo systémovou lištu. Změny ihned promítni do náhledu bez restartu odpočtu. Zachovej dostupnost všech akcí klávesnicí a viditelný fokus v panelu.

## Pohyb a maskot

Udržuj dojem jediného objektu. Při výběru délky nech ostatní buňky vyblednout a zvolenou buňku proměň ve widget. Ovládání jemně vysuň se zpomalením a malým přesahem do 3 % s následným návratem. Při skrytí spoj posun o 8 px k okraji, zmenšení a prolnutí do průhlednosti. Při návratu pohyb obrať. Přechody trvají zhruba 180–300 ms. Při rychlém přepínání plynule změň směr. Respektuj omezení pohybu v systému. Číslice při odpočtu neposkakují, maskot se sám nehýbe a závěr nemá žádný zvláštní pohybový efekt.

Schválená ikona Minutky je tmavě švestková silueta plovoucího tuleně na šeříkovém čtverci se zaoblenými rohy. Zachovej prohnuté tělo, rozdvojený ocas vlevo, krémové bříško a bublinu nad čenichem vpravo. Název Minutka zůstává pracovní. Ikonu použij v systému a ve výběru délky. Při odpočtu nech prostor číslicím a průběhu. Pro 16 a 32 px zkontroluj čitelnost siluety a podle potřeby zjednoduš detaily obličeje.

Vybranou ikonu a náhledy ovládání najdeš na prvních třech stranách dokumentu [Minutka.pdf](https://chatgpt.com/library?file_id=libfile_fde3_f-ff3d7d7d529081918d03cd4a5f87bb24_2d7f8e8ca8a481918a79e44d655af852\&account_id=personal).

## Zvuk

Při přechodu na nulu přehraj jednou měkké dvojzvučí, například C5 a E5 s odstupem 150 ms, pozvolným náběhem a dozvukem do 0,8 s celkem. Začni na 20 % hlasitosti aplikace. Nabídni ztlumení, hlasitost a „Přehrát ukázku“. Žádné tikání, závěrečné varování, systémové notifikace ani vyskakovací okno. Bez zvukového zařízení funguje odpočet dál.

## Implementace a ověření rizik

Preferuj C++20, CMake a staticky linkované SDL3. Pro malý rozsah použij vlastní kreslení jednoduchých tvarů a lehkou staticky přilinkovanou rasterizaci písma. Vlož font, ikonu a zvuk do programu nebo zvuk syntetizuj. Zajisti ovládání buněk a tlačítek klávesnicí. Pokud vlastní kreslení omezuje přístupnost, popiš konkrétní omezení.

Odděl časovač od vykreslování, ukládání předvoleb a systémové vrstvy okna. Jako první ověř průhledné rohy, škálování, pozici, připnutí nad běžnými okny a psaní do jiné aplikace. Aktualizace widgetu ani doběhnutí nesmí aktivovat okno. Při výslovném otevření nastavení může panel přijmout fokus. Nevyžaduj překrytí zamčené obrazovky, systémových dialogů ani exkluzivního fullscreenu.

Windows a Linux jsou hlavní cíle. Na Windows ověř topmost bez aktivace, na X11 respektování požadavku správcem oken. Na Waylandu otestuj zejména Hyprland. Pro podporované kompozitory prověř samostatný povrch přes wlr-layer-shell s ukotvením, bez rezervace prostoru a bez požadavku na klávesnicový fokus v pasivním režimu. Ovládací panel může být samostatné běžné okno. Nepředpokládej, že stačí změnit příznak existujícího okna SDL. Při omezení pohybu nabídni kotvy a odsazení. Kde připnutí chybí, zobraz běžné okno a v nastavení srozumitelně vysvětli omezení i případné pravidlo správce oken. Nezapisuj do konfigurace kompozitoru. macOS je další cíl po ověření obou hlavních platforem.

## Přesnost a spotřeba

Počítej zbývající čas z cílového okamžiku vůči monotónním hodinám zahrnujícím uspání nebo použij ekvivalentní platformní řešení. Změna systémových hodin výsledek neovlivní. Po probuzení přepočítej stav, při vypršení během spánku ukaž nulu bez opožděného zvuku. Pozastavený odpočet se během spánku nemění.

Čekej na vstup nebo další viditelnou změnu, vynech nepřetržitou herní smyčku. Při pauze a po skončení překresluj jen při události. Změř spotřebu CPU a paměti v klidu a při běhu. Nastavení ukládej lokálně do uživatelského konfiguračního adresáře. Poškozený soubor nesmí zabránit spuštění. Po odpojení monitoru vrať widget na dostupnou plochu. Po ukončení procesu se rozpracovaný čas neobnovuje.

## Distribuce

Pro každou kombinaci systému a architektury vytvoř vlastní sestavení. Přenosná varianta musí jít spustit přímo bez instalace, připojení k internetu, sousední složky s daty nebo ruční instalace runtime. Závislosti třetích stran linkuj staticky, kde to licence a platforma dovolí. Systémové knihovny OS jsou přípustné. Vždy dolož skutečné dynamické závislosti a minimální podporované prostředí.

Windows — nabídni samostatný minutka.exe bez konzolového okna, se statickým MSVC runtime včetně závislostí a bez přibalených DLL třetích stran. Volitelný instalátor pro uživatele vytvoří položku ve Startu, nabídne zástupce na ploše a přidání adresáře do uživatelské PATH.

Linux — nabídni spustitelný soubor minutka a instalaci pro uživatele do \~/.local/bin s položkou .desktop a ikonou v adresářích XDG. Ověř dostupnost příkazu v PATH. Pokud adresář chybí, nabídni postup pro používaný shell. Pro NixOS připrav balíček nebo flake s příkazem a desktopovou položkou. Ověř zvlášť funkčnost mimo běžné distribuce s FHS.

macOS — při realizaci dodej samostatně přenositelný balíček Minutka.app a volitelný odkaz na příkaz minutka. Rozliš lokálně ověřený build od podepsané a notarizované distribuce.

Příkaz `minutka` i zástupce otevřou výběr, při existující instanci ji zobrazí bez ztráty stavu. `minutka 15` spustí úsek pouze v neaktivním stavu. Přijímej jen šest délek z nabídky. `minutka --toggle` přepíná viditelnost existující instance. Neplatný argument vypíše srozumitelnou chybu. Registrace aplikace patří do nabídky aplikací. Volitelné spuštění při přihlášení otevře výběr délky a je ve výchozím stavu vypnuté. Systémová služba ani trvale běžící pomocný proces nejsou potřeba. Odinstalace odstraní pouze vlastní zástupce a vlastní změny PATH, zachová cizí položky.

## Co odevzdat a jak posoudit výsledek

Dodej zdrojový projekt, reprodukovatelné příkazy pro sestavení, instalační a odinstalační postup, licence, testy s řízenými hodinami a snímky výběru délky, běhu, pauzy a konce. U každé platformy rozliš skutečně vyzkoušené chování, připravené sestavení a zbývající omezení. Neoznačuj neotestované platformy za hotové.

- Ověř všech šest délek, včetně zobrazení 60 bez hodin. Při přechodu z 61 na 60 sekund se změní jen běžný údaj a průběh. Ověř pauzu, ruční ukončení, jediný zvuk při doběhnutí a opakovaný start. Otestuj skrytí při běhu i pauze, dokončení ve skrytém stavu, kolizi zkratky a návrat přes zástupce.

- Při psaní v editoru přepni mezi běžnými okny a nech čas doběhnout. Widget zůstane na podporovaných systémech vidět a všechny stisky kláves dostane editor.

- Zkontroluj 100%, 150% a 200% škálování, odpojení monitoru, chybějící audio, ztlumení a probuzení po termínu.

- Otestuj přenosnou verzi na čistém systému bez vývojářských nástrojů a instalovanou verzi z nabídky aplikací i nového terminálu.

Rozsah první verze drž u jednoho odpočtu. Vynech účty, síťové služby, statistiky, úkoly, automatické Pomodoro cykly a připomínky.
