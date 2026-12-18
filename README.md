# Minutka 0.1

Jeden plovoucí odpočet bez účtu, sítě a systémových oznámení. Začněte kliknutím na 5, 10, 15, 30, 45 nebo 60 minut. Šipky přesouvají výběr, Enter a mezerník jej potvrzují. Tab a Shift+Tab přecházejí mezi akcemi. V nabídce se třemi tečkami najdete nastavení a ukončení aplikace.

Po spuštění nechte ukazatel asi 180 ms na widgetu nebo klikněte. Klávesnicí otevřete panel po zaměření okna třeba Tabem. Esc jej zavře. Pauza nechá čas stát, Stop vrátí výběr. Tělo widgetu můžete táhnout na běžných oknech. Po skončení klikněte na šipku nebo najeďte myší pro změnu délky. Přepnutí vzhledu zachová přesný zbytek. Tři procentní hodnoty hned pod galerií simulují průběh, další řada procent pod motivy mění velikost. Opakovaným kliknutím na monitor a odsazení přepínáte hodnoty.

**Ctrl + Alt + M** přepíná viditelnost. Na Macu použijte Control + Option + M. V nastavení klikněte na kombinaci a stiskněte Ctrl nebo Alt s písmenem A až Z, případně přidejte Shift. Kombinaci lze vypnout nebo vrátit výchozí. Ve Waylandu rozhoduje portál prostředí. Jestli registrace selže, v systémovém nastavení vlastních klávesových zkratek přidejte příkaz `minutka --toggle` nebo jeho absolutní cestu. V Hyprlandu lze použít například `bind = CTRL ALT, M, exec, minutka --toggle`. Aplikace sama konfiguraci nemění.

## Příkazy

```sh
minutka
minutka 15
minutka --toggle
```

Druhé spuštění zobrazí stávající instanci. Číslo spustí nový úsek jen ve výběru nebo po doběhnutí. Bez běžící instance přepínač nic neudělá. Neplatný argument vrací kód 2. Při ukončení procesu se rozpracovaný čas zahodí. Předvolby jsou v souboru `settings` pod uživatelskou cestou SDL pro Minutka/Minutka (Linux standardně `~/.local/share/Minutka/Minutka`, Windows v AppData/Roaming a macOS v Library/Application Support). Odinstalace je ponechá.

## Spuštění a instalace

### macOS

Rozbalte archiv a přetáhněte Minutka.app do Aplikací nebo ji spusťte přímo. Balíček má lokální ad hoc podpis, chybí Developer ID a notarizace. Minimální cíl sestavení je macOS 13. Volitelně po instalaci do /Applications vytvořte odkaz v uživatelské PATH.

```sh
mkdir -p "$HOME/.local/bin"
ln -s /Applications/Minutka.app/Contents/MacOS/Minutka "$HOME/.local/bin/minutka"
```

Volitelné spuštění při přihlášení lze přidat v nastavení systému v položkách přihlášení. Pro odebrání ukončete Minutku, odstraňte ji z položek přihlášení, smažte balíček a případný vlastní symbolický odkaz.

### Windows

Na 64bitových Windows 10 nebo 11 vyberte x64 nebo ARM64 podle procesoru. Spusťte minutka.exe. Jde o předpokládanou kompatibilitu. Pro instalátor vložte soubor EXE vedle Minutka.iss a přeložte skript v Inno Setup 6 příkazem `ISCC.exe Minutka.iss`. Nabízí Start a volitelně plochu, uživatelskou PATH a spuštění po přihlášení. Odinstalace přes Nainstalované aplikace. U přenosné verze stačí smazat EXE. Instalační skript nebyl spuštěn.

### Linux

Rozbalte archiv pro příslušnou architekturu. Pro přímé spuštění stačí soubor `./minutka` a kompatibilní grafický systém. Ověřený základ je Debian 12. Počítejte s glibc 2.36, X11, libwayland-client a GIO/GLib i při použití jednoho backendu. Úplný seznam při spuštění uvádí ldd.txt. SDL navíc podle prostředí načítá grafické, zvukové a další systémové ovladače. Zvuk není podmínkou odpočtu.

```sh
./install.sh
# případně místo toho se spuštěním po přihlášení
./install.sh autostart
command -v minutka
# odebrání ze stejného rozbaleného adresáře
./install.sh remove
```

Instalátor použije ~/.local/bin a XDG. Vypíše postup doplnění PATH pro používaný shell. Pokud se cesta změnila, otevřete nový terminál. Odinstalátor ponechá upravenou binárku či ikonu a nemění PATH. Na NixOS ve zdrojovém adresáři použijte `nix-build default.nix`, potom `./result/bin/minutka`, případně přidejte `(pkgs.callPackage ./default.nix {})` do uživatelských balíčků. Definice je neověřená a závisí na místním nixpkgs.

## Překlad ze zdrojů

CMake 3.22+, C++20, přiložené SDL 3.2.20 a stb_truetype. Písmo a ikona jsou vloženy v assets.h. Stačí archiv zdrojů, při překladu se nic nestahuje. Na Debianu viz instalace vývojových knihoven v linux-build.sh. Skript je určen pro jednorázový kontejner se zdroji v /src a výstupem v /out. GIO zapíná portál, wayland-scanner a wayland-client zapínají vlastní povrch.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j 4
ctest --test-dir build -C Release --output-on-failure
cmake --build build --target window_probe
```

Pro macOS s Command Line Tools přidejte ke konfiguraci `-DCMAKE_OSX_ARCHITECTURES='arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=13.0`. Lokální podpis vytvoří `codesign --force --sign - build/Minutka.app`. Na Windows s Visual Studio 2022 použijte pro každou architekturu nový adresář a přidejte `-A x64` nebo `-A ARM64`. Projekt volí statický MSVC runtime. Přiložené EXE vznikly alternativně pomocí LLVM-MinGW 20250613 UCRT na macOS, bez MSVC. Po přidání jeho bin do PATH lze výsledek zopakovat takto.

```sh
arch=x86_64 # nebo aarch64
target=$arch-w64-mingw32
cmake -S . -B "win-$arch" -DCMAKE_SYSTEM_NAME=Windows -DCMAKE_SYSTEM_PROCESSOR="$arch" \
  -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER="$target-clang" \
  -DCMAKE_CXX_COMPILER="$target-clang++" -DCMAKE_RC_COMPILER="$target-windres"
cmake --build "win-$arch" -j 4
llvm-objdump -p "win-$arch/minutka.exe"
```

## Zdroje a licence

- SDL 3.2.20 ze sdl.org, zlib, viz SDL3-3.2.20/LICENSE.txt. SHA-256 zdrojového tar.gz je 467600ae090dd28616fa37369faf4e3143198ff1da37729b552137e47f751a67.
- stb_truetype z projektu nothings/stb má licenci MIT nebo public domain. Znění je na konci hlavičky.
- Comfortaa z google/fonts, ofl/comfortaa. Statický řez 700 vytvořený pomocí fontTools nese kvůli vyhrazenému jménu vlastní název MinutkaRounded. Podmínky SIL OFL 1.1 jsou v OFL.txt.
- Tulení ikona pochází z první strany předaného Minutka.pdf. Pro systémové velikosti má průhledné rohy. Práva k předloze zůstávají jejím vlastníkům.
- layer.xml z projektu swaywm/wlr-protocols obsahuje vlastní licenční text. Argument namespace je kvůli syntaxi C++ přejmenovaný na app_namespace.
- Další licenční texty jsou u balíčků. Zdrojům Minutky není bez pokynu autora přiřazena veřejná licence.
