DREAM SYNTH OS 0.7.1-alpha — RETRO LCD — BLACKBOX — WERSJA EKSPERYMENTALNA
Saturday Audio Solutions
Samodzielny firmware BlackBox (Legacy i Modern), bez wcześniejszego instalowania COMPUTE. Wszystkie menu urządzenia w języku angielskim.

INSTALACJA
1. Rozpakuj CAŁE archiwum. Potrzebny jest Python 3 oraz aktualny Chrome lub Edge.
2. Windows: START-Windows.bat. macOS: START-macOS.command (lub Terminal: python3 START.py). Otwórz adres localhost podany w oknie.
3. Podłącz BlackBox przez USB. Instalator wybiera właściwy profil dopiero po odczycie sprzętu i pełnej kopii zapasowej. Nie wybieraj ręcznie FWSC w programie producenta.
4. Zachowaj sprawdzoną kopię stockowego NOR na innym nośniku. Nie odłączaj USB i zasilania w trakcie zapisu. Stockowe dźwięki i ustawienia zostaną zastąpione; Resume korzysta z tej samej kopii.
5. Czysta instalacja tworzy bank 16 presetów i 11 modułów. Aktualizacja istniejącej instalacji LIB6 zachowuje bibliotekę i presety; w edytorze USB należy zaktualizować cztery moduły: Velvet Reed, Broken Glass, Deep Resonance i Vintage Poly (v2); w przypadku aktualizacji z 0.6.x także pozostałe wymagane moduły. Nie usuwaj istniejących presetów bez backupu.
6. Powrót do 0.7.0-alpha (wcześniejszy eksperymentalny obraz): do adresu lokalnego instalatora dodaj ?version=0.9.6-dream.0.7.0. Dokumentacja przywracania stock pozostaje w instalatorze. Nowsze presety z nowymi modelami nie będą odtwarzalne bez odpowiadających modułów.

ZMIANY
Retro LCD, powiększony Dream Synth OS, logo SAS, ekran bieżącego presetu i pięciu modułów; brak Performance Mode. FX: synteza, hold FX: wybór silnika. MOD+DLY: zarządzanie presetami. FX+AMP: tuner. Oba footswitche: Freeze. HOME+FX: recovery. Wzmacniacz/kolumna nie są częścią Dream DSP.
Silniki: Bowed Strings, Harmonic Synth, Velvet Reed, Broken Glass, Deep Resonance, Vintage Poly. 90% maksymalny budżet DSP, nominalny zegar, dopuszczane bloki 8/16, bez celowych prób przeciążeniowych podczas gry. 1,4 ms jest celem, NIE zmierzoną latencją urządzenia.
Presety: wtyczka eksportuje DreamSynth-6 (stare modele) lub DreamSynth-7 (nowe modele), 33 wspólne wartości. USB editor: Import .llp / Dream JSON, wybór slotu i jawne potwierdzenie. Nie ma bezpośredniego zapisu z DAW.

UWAGA. Eksperymentalna wersja, przeznaczona do kontrolowanych testów laboratoryjnych na urządzeniu z możliwością przywrócenia. Obie paczki natywne przeszły kompilację i weryfikację CRC/loader/układu pamięci. Offline sprawdzono 11 modułów, 16 presetów i obszary chronione. Nie wykonano fizycznego flashowania, pomiaru obciążenia/latencji ani testu przywracania stock. Nie używaj na koncercie zanim przejdzie testy fizyczne.
Kod źródłowy, GPL i instrukcje kompilacji desktop VST3 Windows x64 oraz AU macOS arm64 są w osobnej paczce źródłowej Dream Synth OS 0.7.1. Instalator NIE zawiera skompilowanych pluginów.


PRESET MANAGER — PLUGIN 0.7.2 / FIRMWARE 0.7.1
1. Włącz ten lokalny launcher i przejdź do Editor w Chrome lub Edge.
2. Połącz BlackBox przez USB, wybierz docelowy bank i kliknij Enable plugin sync. Pozostaw okno edytora otwarte (najlepiej widoczne).
3. W pluginie kliknij SYNC USB (lub REFRESH DEVICE). Wybierz slot; READ TO PLUGIN pobiera zapisany preset. SAVE AS zapisuje go lokalnie.
4. Przygotuj brzmienie i nazwę do 16 znaków ASCII. Zatrzymaj grę, kliknij SEND TO DEVICE, sprawdź komunikat i kliknij CONFIRM SEND.
5. Oczekuj Saved to BlackBox / read-back verified. Preset zapisuje się w banku, ale nie jest automatycznie aktywowany.
6. Jeśli odpowiedź nie nadejdzie, odśwież urządzenie przed kolejną próbą. Nigdy nie ponawiaj zapisu automatycznie.
Wymagany aktualny firmware 0.7.1 i odpowiadające mu moduły (cztery rozszerzone modele w wersji 2). Transfer dotyczy parametrów DSP, nie konfiguracji MIDI/pedału. W razie ograniczeń sandboxu DAW nadal działa eksport/import JSON. Transfer może zatrzymać audio na czas zapisu Flash; nie używaj go podczas występu.
