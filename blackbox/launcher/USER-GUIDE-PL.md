# Dream Synth OS 0.9.2 Beta — szybka instrukcja

## 1. Podłącz i graj
Gitara → INPUT BlackBox → OUTPUT → interfejs audio / wzmacniacz / monitor.
Podłącz zasilanie i zaczekaj na pierwszy preset w banku DEFAULT.
Jeżeli biblioteka jest pusta: w instalatorze użyj **Restore factory presets**.

## 2. Trzy gesty — tylko trzy

```
          DREAM SYNTH OS
      ┌─────────────────┐
      │ P04  BOWED PAD  │
      │ SYN MOD DLY REV │
      └─────────────────┘
         ◉         ◉
       LEWY      PRAWY
         ↓         ↑
    POPRZEDNI   NASTĘPNY
```

Naciśnij i puść lewy/prawy: przejście o jeden zapisany preset. Długie przytrzymanie pojedynczego przycisku też zmienia tylko jeden preset po puszczeniu. Nie zmienia BPM.

```
         ◉ ═══════ ◉
             ↓
           TUNER
```

Przytrzymaj oba przez około 0,35 sekundy. Aby wrócić, przytrzymaj ponownie. Zwolnienie przycisków po tunerze nie zmienia presetu.

## 3. Edycja brzmienia
- PARA: naciśnij, aby wejść do menu; obracaj, aby wybrać; naciśnij, aby potwierdzić.
- HOME: ekran presetu; dłuższe naciśnięcie: system.
- FX: SYNTH; AMP: ENVELOPE; MOD: CHORUS; DLY: DELAY; REV: REVERB; CAB: SYSTEM.
- MOD + DLY: zarządzanie presetami. Zapisz edytowany preset przed zmianą.
- Tap Tempo: menu PARA; krótkie naciśnięcia PARA wyznaczają tempo, długie lub HOME zamyka ekran.
- MASTER: głośność.

## 4. Plugin
Windows VST3 / macOS AU. Edytuj dźwięk, zapisz lokalny preset. Podłącz BlackBox przez USB, wybierz wejście i wyjście MIDI w pluginie, odśwież listę slotów, wybierz docelowy slot, SEND TO DEVICE i CONFIRM. READ TO PLUGIN pobiera zapisany preset ze sprzętu. Nie odłączaj USB podczas transferu.

## 5. Aktualizacja
Zrób pełny backup przed aktualizacją. Stare brzmienia zawierające wycofany moduł są normalizowane przy odczycie/ładowaniu; pozostałe parametry są zachowywane. Clean Install zastępuje bibliotekę fabryczną dopiero po kopii zapasowej. Beta wymaga fizycznych prób przed użyciem koncertowym.
