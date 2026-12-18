# Ověření Minutky 0.1

| Platforma | Skutečně provedeno | Co zůstává |
| --- | --- | --- |
| Debian 12 ARM64, Xvfb a Openbox | Překlad, CTest, X11 zkratka i kolize, geometrie, připnutí, psaní, doběhnutí, restart, instalace a odebrání | Fyzické monitory, kompozitor s průhledností na X11, delší měření |
| Wayland ARM64, Sway s virtuálním výstupem | Samostatná role layer-shell v4, průhlednost, kotva a skrytí. Skutečná komunikace s testovací službou GlobalShortcuts na soukromé sběrnici a návrat bez portálu | Hyprland, interakce se skutečným systémovým dialogem, prostředí bez layer-shell |
| Debian 12 x86_64 v emulaci | Překlad, CTest, start pod Xvfb, běh procesu při příkazech pro start, skrytí a návrat | Přímý test na x86_64, opakování rozšířených testů z ARM64 |
| Windows x64 a ARM64 | Křížový překlad, kontrola grafického subsystému a importů. Oba soubory používají pouze systémová API včetně UCRT | Žádný běhový test. Ověřit fokus, topmost, kolize, DPI, zvuk, čistý systém, MSVC /MT a instalátor |
| macOS ARM64 | Testovací okno na 200 %, testy modelu, spuštění finálního balíčku, příkazy z druhého procesu, měření, ověření lokálního podpisu | Fyzická klávesová zkratka, návrat z Docku, test psaní až do konce, distribuce přes Gatekeeper |
| macOS Intel | Sestavená druhá architektura v univerzálním balíčku, zkontrolované závislosti | Běh na Intel Macu |
| NixOS | Připraven default.nix | Překlad, dostupnost ovladačů mimo FHS a spuštění z nabídky |

## Výsledky

- tests.cpp předává modelu zadaný čas. Kontroluje šest délek, 61 a 60 sekund, poslední milisekundu, polovinu, zbývající třicetinu, pauzu, skrytí, návrat, restart, zastavení, zpožděné probuzení, jediný požadavek na zvuk, neplatné vstupy a poškozené preference. Testy zvukového požadavku neověřují fyzický výstup.
- x11-test.sh s cílem fast_test zrychluje pouze modelové hodiny 30×. Openbox hlásil _NET_WM_STATE_ABOVE. Po skrytí a návratu přes druhou instanci, rozbalení a vypršení měl stále fokus xterm. Jeho vstup obsahoval všech deset řádků abc. Kliknutí na šipku vrátilo stav odpočtu. Testování odhalilo přebírání fokusu po návratu a zdvojení kliknutí přes XTest. Po opravách testy prošly.
- x11-extra.sh při vynucení měřítka SDL 1 / 1,5 / 2 naměřil kruhy 76 / 114 / 152 px a odsazení 16 / 24 / 32 px. Proběhlo otevření panelu, kliknutí na pauzu, otevření nastavení, skrytí a návrat. check_collision obsadil jinou kombinaci z druhého spojení X11 a po neúspěšné změně ověřil zachování Ctrl+Alt+M.
- sway-test.sh snímal obraz 1280 × 720 pomocí grim. Rozdíl před skrytím a po něm i po návratu ležel mezi (1188,16) a (1264,92). Stejný výsledek dal portal-test.py s dvojitým Activated, jedním Deactivated a následnou aktivací. Snímky jsou ve snimky/sway. Bez podpory layer-shell v4 se volí běžné okno, jehož polohu a připnutí řídí kompozitor. Na Waylandu se používají kotvy místo tažení. Pořadí výstupů se může lišit od pořadí SDL.
- clean-test.sh na novém Debianu ARM64 s běžnými grafickými knihovnami, bez G++, spustil samostatnou kopii, položku přes gio launch a příkaz z nového shellu s doplněnou PATH. install-test.sh ověřil i volitelný autostart, odebrání a zachování cizího souboru.
- Na Macu naměřil window_probe pozici (1420,49), odpovídající výpočtu z pracovní oblasti. SDL hlásilo měřítko 2, připnutí a nulový fokus. Toto byl test samostatného pasivního okna.
- Snímky výběru, tří průběhů, pauzy, nastavení a konce v adresáři snimky jsou výstupem vykreslovače aplikace při měřítku 2× se zadaným časem. Na Macu je vytvoří cíl capture do /tmp ve formátu BMP. Pro předání byly převedeny do PNG. Vedle nich jsou skutečné snímky plochy ze Sway. Ikona byla zkontrolována i při 16 a 32 px.

## Spotřeba

Krátké vzorky ps ze smoke.sh. První po 4 sekundách ve výběru, druhý 5 sekund po spuštění 15minutového odpočtu. RSS v KiB. CPU v procentech je údaj ps včetně vlivu startu, na Linuxu průměr za dosavadní běh procesu. Prostředí mezi sebou nelze přímo srovnávat.

| Prostředí | CPU výběr | RSS výběr | CPU běh | RSS běh |
| --- | ---: | ---: | ---: | ---: |
| Mac ARM64 | 3,0 | 78 672 | 0,0 | 77 712 |
| Linux ARM64 ve VM | 0,9 | 96 048 | 0,5 | 96 400 |
| Linux x64 v emulaci | 63,7 | 218 844 | 31,2 | 218 488 |

U x64 zahrnuje údaj emulaci. Na Macu vzrostl kumulativní CPU čas v pětisekundovém intervalu z 0,17 na 0,18 s. Aplikace překresluje běžící průběh po 500 ms a při změně minuty, rychleji jen při krátkých přechodech. V klidu čeká na události. Linux při čekání navíc kontroluje zkratku po 100 ms. Skrytý běh nevyžaduje vykreslování.

## Omezení

Vlastní kreslené prvky nemají samostatné objekty v UI Automation, VoiceOver ani AT-SPI. Název okna po vypršení je „Spustit znovu“, čtečka nemusí prvek rozpoznat jako tlačítko. Klávesnice funguje přes fokus okna. Omezení pohybu se čte ze systému na Macu a Windows, na Linuxu z nastavení GNOME, pokud je dostupné. Jinak jsou na Linuxu přechody vypnuté. Na malých pracovních plochách při vysokém DPI se nemusí vejít celé nastavení.

Ve skutečném zařízení zbývá prověřit vytažení monitoru, spánek přes termín, chování bez zvukového zařízení, ztlumení a hlasitost dvojzvučí. Vynechání opožděného zvuku využívá mezeru mezi probuzeními smyčky a zpoždění proti cíli. Velmi krátké uspání tak nemusí být odlišitelné od běžného čekání. Systémové výjimky typu zamčená obrazovka, exkluzivní fullscreen a zabezpečené dialogy nejsou cílem připnutí.
