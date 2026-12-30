# Dream Synth OS 0.2.0 — alpha source

Nakładka GPL-3.0-only na dostarczone compute-blackbox (archiwum 23885f19286eef30035b66c9f0d6328b8d5dde8d). Skopiuj foldery modules, desktop i .github z tego ZIP do katalogu repozytorium. To **kod źródłowy, nie gotowy VST3, LLFX ani firmware**.

## Silnik i parametry
Wspólny silnik C dla JUCE i COMPUTE LLFX, bez MIDI i niezależnych oscylatorów. Trzy zakresy harmoniczne, dynamiczny filtr rezonansowy, obwiednia. Parametry MIX, DRIVE, OCTAVE, TONE, SWEEP, ATTACK, RELEASE, LEVEL, RESONANCE (0–100), z istniejącymi indeksami 0–7 zachowanymi. OCTAVE steruje harmonicznymi parzystymi, nie jest polifonicznym pitch shifterem. Akordy mogą generować intermodulację. Aktualizacja współczynników co 16 próbek, 264 B stanu stereo w LLFX. Brak jawnego bufora DSP nie oznacza zerowego opóźnienia analogowego. Presety DP LEAD, DP RHYTHM, CANDY LEAD są roboczymi punktami wyjścia, nie dopasowane odsłuchowo do referencji. Bez preampu Tascam; chorus/delay/reverb pozostają zewnętrznymi efektami w tej wersji.

## Budowanie
BlackBox wymaga zgodnego COMPUTE ABI 1.4 i Micro Presets, nie stock ANN. Z katalogu głównego:
```sh
sh tools/setup-toolchain.sh
make build/modules/pedal-effects/glassynth.llfx
```
Od wersji 0.6.0 VST3 jest wyłącznie dla Windows (JUCE 8, CMake 3.22+, Visual Studio C++). Kompilacja macOS to wyłącznie [AU](README-AU.md).
```sh
cmake -S desktop/glassynth -B build/glassynth-vst -DJUCE_ROOT="/path/to/JUCE" -DCMAKE_BUILD_TYPE=Release
cmake --build build/glassynth-vst --config Release
```
VST3 w build/glassynth-vst/Glassynth_artefacts/Release/VST3/. Workflow .github/workflows/dream-synth.yml przygotowuje te kompilacje na GitHub Actions po ręcznym uruchomieniu, ale nie został jeszcze uruchomiony. Brak zweryfikowanego podpisu/notarization oraz testu DAW.

## Presety
VST eksportuje/importuje JSON DreamSynth-2 (9 parametrów); czyta również Glassynth-1, dodając domyślną rezonancję. Do transferu na pedal v2 użyj eksportu Micro Preset z dokładnie tej wersji LLFX jako template — zachowuje rzeczywisty hash schematu.
```sh
python3 desktop/glassynth/preset_bridge.py to-pedal dp-lead.json template.json pedal.json --name "My Lead"
python3 desktop/glassynth/preset_bridge.py to-vst exported-pedal.json desktop.json
```
Konwersja dotyczy jednego modułu synth, nie całej sesji DAW. Zapis do schematu v1 odrzucany zamiast utraty parametru.

## Przygotowanie firmware
factory-seed.mjs korzysta z upstreamowych procedur LIB6 do przygotowania **offline** obrazu biblioteki wide z bankiem DREAM SYNTH. Zachowuje wymagany bank DEFAULT. Nie modyfikuje bootloadera ani aplikacji firmware i nie zapisuje do USB. Nie jest samodzielnym instalatorem. Do integracji potrzebne są właściwe obrazy dla rewizji urządzeń, natywne LLFX i pełna kwalifikacja instalacji bezpośrednio ze stock wraz z odzyskiwaniem. Nie wgrywać eksperymentalnych plików do urządzenia.

## Testy
```sh
python3 desktop/glassynth/generate.py --check
cc -std=c11 -O2 -Wall -Wextra -Werror -I sdk/llfx desktop/glassynth/test.c modules/pedal-effects/glassynth.c -lm -o dream-test
./dream-test
node desktop/glassynth/test-factory.mjs
# Po kompilacji natywnej dodatkowo:
node desktop/glassynth/test-factory.mjs build/modules/pedal-effects/glassynth.llfx
```
Lokalnie PASS: 44.1/48/96 kHz, kontrolki, dry unity, cisza, automatyzacja, identyczność próbka w próbkę z hostowym adapterem LLFX w 48 kHz/DMA 8 i 16; transfer JSON na fiksturze; odczyt banku z upstreamowym modułem LLFX i kontrola wybranych obszarów chronionych. Wariant z natywnym Dream Synth LLFX nieuruchomiony. Brak CMake/JUCE i kompilatora JieLi w tym środowisku; brak pomiarów docelowego CPU, SRAM/DMA, testów sprzętowych, odsłuchu i niezależnej recenzji. ZIP upstream nie zawiera Git historii potrzebnej agent_checks. Nie potwierdzono jeszcze zgodności instalatora z rewizjami BlackBox.
