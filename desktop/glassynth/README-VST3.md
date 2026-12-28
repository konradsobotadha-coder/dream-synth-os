# DREAM SYNTH OS — VST3 alpha 0.3.0

Samodzielny projekt źródłowy wtyczki. Jest to **efekt gitarowy audio** (mono lub stereo), nie instrument MIDI.
Wykorzystuje ten sam kod DSP i dziewięć parametrów co LLFX 0.2.0. Identyfikator VST3 oraz format DreamSynth-2 pozostają bez zmian. Wygląd nawiązuje do interfejsu Dream Synth OS na BlackBoxie.

## Sterowanie
* HOME: ekran aktywnego presetu, PARA wybiera jeden z trzech, LOAD ładuje go.
* FX: DRIVE, OCTAVE (harmoniczne), TONE, RESONANCE.
* AMP: SWEEP, ATTACK, RELEASE.
* CAB: MIX, LEVEL. MASTER reguluje ten sam LEVEL (nie ma niezależnego gainu).
* PARA: wybiera wiersz; EDIT przełącza na regulację, OK wraca do wyboru. Wiersze można też regulować bezpośrednio myszą.
* PREV/NEXT: poprzedni/następny preset. Gwiazdka oznacza nastawy inne niż fabryczne.
* MOD/DLY/REV: sekcje jeszcze niedostępne; użyj efektów DAW lub zewnętrznych.
* Import/Export JSON: kompatybilny format DreamSynth-2, stary Glassynth-1 odczytywany z domyślną rezonancją.

## Wariant A — GitHub Actions (bez własnego kompilatora)
1. Stwórz własne prywatne repozytorium i umieść w nim zawartość ZIP z zachowaniem ukrytego katalogu .github.
2. W Actions wybierz "Dream Synth VST3 alpha", Run workflow. Workflow uruchamia się także po zmianach źródeł.
3. Po zielonym statusie pobierz artefakt właściwy dla OS. W środku znajduje się ZIP z pełnym bundle VST3.
4. Nie traktuj zielonego buildu jako testu DAW ani jako oficjalnie podpisanego wydania.

## Wariant B — lokalnie
CMake 3.22+, Git, zainstalowane Xcode/Command Line Tools (macOS) albo Visual Studio 2022 z Desktop development with C++ (Windows). CMake pobiera przypiętą wersję JUCE; można zamiast tego podać -DJUCE_ROOT=/ścieżka/do/JUCE.

macOS:
```sh
cmake -S desktop/glassynth -B build -DCMAKE_BUILD_TYPE=Release "-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64"
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Windows (PowerShell):
```powershell
cmake -S desktop/glassynth -B build -A x64
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Wynik: build/Glassynth_artefacts/Release/VST3/Dream Synth.vst3 (pełny bundle).
Umieść pełny folder .vst3 w katalogu wtyczek VST3 używanym przez DAW, uruchom ponowne skanowanie, dodaj Dream Synth jako efekt audio na kanale gitary.
Na macOS kompilacja CI stosuje podpis ad hoc, bez notarization; na Windows nie ma podpisu wydawcy.

## Stan weryfikacji
PASS: test modelu panelu (mapowanie wszystkich parametrów, przyciski, tryb edycji, trzy presety), kontrola manifestu i pełne istniejące testy hostowego DSP. W tej sesji nie ma CMake, JUCE, SDK macOS ani kompilatora Windows; próba pobrania JUCE nie powiodła się. Workflow, integracja JUCE, widok natywnego okna i binaria dla obu OS nie zostały uruchomione. Presety nie zostały dostrojone odsłuchowo do referencji. Nie dystrybuować jako zweryfikowanego produktu.

Licencja: GPL-3.0-only. Pełny kod DSP i VST dostarczony w archiwum. Zewnętrzny framework JUCE pobierany oddzielnie. 
