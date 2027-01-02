# Dream Synth OS 0.9.2-beta — tester guide
## Aktualny status
Autor projektu potwierdził, że 0.9.2 Beta działa poprawnie na urządzeniu w praktyce. To pozytywny wynik użytkowy; nie zastępuje udokumentowanych pomiarów latencji, długotrwałego obciążenia oraz kwalifikacji wszystkich rewizji sprzętu i DAW.

## Przed testem
To kontrolowana wersja beta, NIE wydanie sceniczne. Testuj z możliwością recovery, kopią stock NOR na osobnym nośniku oraz z odłączonym nagłośnieniem lub małą głośnością. Instalator jest osobny tylko na potrzeby flashowania. Synchronizacja presetów odbywa się w AU/VST3 i nie wymaga żadnego launchera.
- BlackBox Legacy i Modern: instalator dobiera profil po identyfikacji i backupie. Nie wybieraj ręcznie FWSC. Po migracji sprawdź wersję 0.9.2-beta i LLFX BOW CHORUS v5, Velvet Reed / Broken Glass / Deep Resonance / Vintage Poly v2. Aktualizacja zachowuje bibliotekę; nowa instalacja uruchamia pierwszy bank, a migracja pierwszy niepusty bank bez nadpisywania danych. Zrób dodatkową kopię.
- Windows x64 VST3 / macOS arm64 AU: instaluj tylko binarną paczkę z zakończonych sukcesem testów CI, nie paczkę źródłową. Nie otwieraj edytora USB równocześnie.
- W pluginie wybierz BlackBox USB MIDI IN i OUT. REFRESH DEVICE. Tylko 31 wspólnych parametrów i cztery etapy Dream. Starsze/obce łańcuchy mogą pozostać w banku, lecz nie są synchronizowane w formacie Dream.
## Testy do zgłoszenia
| Test | Oczekiwanie |
|---|---|
| Czysta instalacja i aktualizacja LIB6 | właściwy profil, zachowane dane / Dream factory 13 |
| Recall P00-P12 po kolei i losowo, 100 zmian | brak trwałego zaniku, niekontrolowanego skoku ani restartu |
| 30 minut gry na modelach i maksymalnych efektach | brak dropout/glitch, monitoruj budżet DSP (90% ceiling) |
| Wyjście DI, MIX 0/100, MASTER 50 | przewidywalne poziomy, poprawna dynamika |
| Latencja fizyczna loopback | podaj zmierzoną wartość, rate, bufor i metodę; cel około 3 ms lub mniej, priorytet stabilności |
| USB read/write na wolnym slocie | nazwa, 31 wartości i weryfikacja read-back |
| Bank backup i restore na wolnym banku | kopia do NOWEGO banku, brak automatycznego recall i nadpisania |
| Przerwanie USB podczas operacji | jasny błąd, odświeżenie przed ponowną próbą; nie powtarzaj zapisu w ciemno |
| VST3/AU: save/load projektu, automatyzacja i 100 zmian presetów | bez awarii ani częściowo załadowanej konfiguracji |
| Footswitch: krótko/długo, oba i różna kolejność puszczenia | tylko poprzedni/następny lub tuner, bez BPM i skoków |
| Empty-bank recovery | wszystkie 13 fabrycznych presetów bez powtórnego flashowania |
## Zgłoszenie błędu
Użyj GitHub Issues: https://github.com/konradsobotadha-coder/dream-synth-os/issues
Podaj: profil BlackBox Legacy/Modern, wersję firmware i build ID, wersję pluginu i OS/DAW, preset/parametry, wejście gitary, kroki odtworzenia, częstość, czy audio wraca, stan USB i DSP, ewentualnie nagranie własnego testu i log. Nie wysyłaj publicznie backupu NOR ani danych prywatnych. Problemy z audio lub recovery zgłoś jako blokujące.
