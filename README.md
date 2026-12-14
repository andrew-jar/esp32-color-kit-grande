

# ESP32 Weather Station Touch – opis zmian względem oryginału

Ten projekt bazuje na oryginalnym repozytorium ThingPulse (`esp32-weather-station-touch`), ale został dostosowany pod wygodniejszą konfigurację, polskie realia i codzienne użycie bez edycji kodu.

## Co zostało zmienione

### 1) Konfiguracja przeniesiona z kodu do pamięci urządzenia
- Usunięto konieczność wpisywania SSID/hasła Wi‑Fi oraz API key OpenWeatherMap bezpośrednio w plikach źródłowych.
- Dodano trwały zapis konfiguracji w NVS (Preferences), dzięki czemu ustawienia pozostają po restarcie.

### 2) Dodany portal konfiguracyjny (WiFiManager)
- Gdy urządzenie nie może połączyć się z Wi‑Fi (lub na żądanie użytkownika), uruchamiany jest portal konfiguracji.
- W portalu można ustawić:
  - dane sieci Wi‑Fi,
  - klucz API OpenWeatherMap,
  - lokalizację (nazwa miasta lub ID miasta OpenWeatherMap).


<img width="356" height="600" alt="20261210_092717" src="https://github.com/user-attachments/assets/aa2769f7-0438-4d12-9646-dc85d3ba7035" />



gdy chcesz zmienić dane:

<img width="397" height="600" alt="20261209_192344" src="https://github.com/user-attachments/assets/5a093d97-e510-4ac5-ba7c-a5dcbc25e92f" />


<img width="383" height="600" alt="20261209_192402" src="https://github.com/user-attachments/assets/0a41ceef-3491-4f0a-b7ee-38bbea7e47d8" />


<img width="515" height="600" alt="2026-12-10_093957" src="https://github.com/user-attachments/assets/7fc62d7b-88bd-4282-a523-dc7285943018" />


### 3) Tryb „konfiguracja z przycisku lub ekranu”
- Dodano obsługę długiego przytrzymania (2 s) przycisku BOOT, które otwiera portal ustawień w dowolnym momencie.
- Jeśli włączony jest dotyk, portal otwiera także przytrzymanie ekranu przez 5 s (`TOUCH_SETTINGS_HOLD_MS`). Krótkie dotknięcie (do 1 s, `TOUCH_TAP_MAX_MS`) na ekranie głównym działa zależnie od miejsca: **lewa połowa zegara i daty** otwiera kalendarz, **prawa połowa** zegar analogowy, **pogoda bieżąca (temperatura)** otwiera wykresy, a **prognoza 4 dni** odświeża pogodę od razu, nie częściej niż co 10 s (`TOUCH_REFRESH_COOLDOWN_MS`), a **słońce i księżyc** otwierają ekran ustawień.
- **Ekran ustawień** (zapisywane w pamięci urządzenia, przetrwają restart): **jasność** (suwak: dotknij paska albo przeciągnij po nim palcem, 5 poziomów, zmienia się na bieżąco) i **tryb nocny** (przyciemnienie między wybranymi godzinami; lewa połowa wiersza godziny zmniejsza, prawa zwiększa) – tylko gdy w `platformio.ini` jest zdefiniowane `TFT_BL`; **jednostki** (°C, m/s albo °F, mph; po powrocie pogoda jest pobierana ponownie, a historia jest zawsze przechowywana w °C); **częstotliwość aktualizacji** pogody (20, 30 lub 60 min); **kalibracja dotyku** (tylko XPT2046, z pytaniem o potwierdzenie); **Wi‑Fi i klucz API** (otwiera portal konfiguracyjny). Na dole dwa przyciski: „Wstecz” wraca na ekran główny, a „O programie” otwiera informacje o programie.
- Okno „O programie” pokazuje nazwę i wersję, autora (`AUTHOR_NAME`), informację o oryginale ThingPulse, **kod QR z linkiem do repozytorium** (`PROJECT_URL`) oraz dane urządzenia: adres IP, siłę sygnału Wi‑Fi, czas ostatniej aktualizacji i czas pracy. Dotknięcie w dowolnym miejscu wraca do ustawień.
- Przycisk BOOT: przytrzymanie 2 s i puszczenie otwiera portal ustawień Wi‑Fi, a przy dotyku XPT2046 przytrzymanie **5 s** uruchamia kalibrację dotyku (ratunek, gdy dotyk przestał trafiać w przyciski).
- Kalendarz pokazuje bieżący miesiąc z podświetlonym dzisiejszym dniem (poniedziałek jako pierwszy dzień tygodnia, sobota i niedziela w tych samych kolorach co data). W wersji polskiej (`LANGUAGE_PL`) **święta państwowe są czerwone** (stałe daty i ruchome liczone od Wielkanocy, a od 2025 r. także Wigilia), a pod siatką widać **dzisiejsze imieniny** (wszystkie imiona z tabeli `namedays_pl.h` w dwóch liniach: pierwsze dwa z etykietą „Imieniny:”, reszta niżej) i nazwę święta. Dotknięcie górnej części ekranu przechodzi do poprzedniego miesiąca, dolnej do następnego, a środkowej wraca na ekran główny.
- **Zegar analogowy:** krótkie dotknięcie prawej połowy pola z zegarem i datą (górna część ekranu głównego) otwiera pełnoekranową tarczę ze wskazówkami godzin, minut i sekund oraz datą. Czas pochodzi z NTP, a dotknięcie w dowolnym miejscu wraca na ekran główny.
- Ekran „Prognoza 3-dniowa” z wykresami temperatury i ciśnienia (24 punkty co 3 h, `CHART_FORECAST_POINTS`) ma automatyczną skalę osi Y i nazwy dni na osi X. Na nim dotknięcie górnej połowy otwiera ekran „Ostatnie 3 dni”, a dolnej wraca na ekran główny.
- Ekran „Ostatnie 3 dni” pokazuje zapisaną historię temperatury i ciśnienia z bieżącej pogody (próbka co aktualizację, nie częściej niż co 10 min). Historia jest zapisywana w pamięci flash (LittleFS, plik `/history.bin`), więc przetrwa zanik zasilania. Zwykłe wgranie programu jej nie kasuje, ale „Upload Filesystem Image” tak. Przerwy w danych dłuższe niż 2 h (np. wyłączone urządzenie) nie są łączone linią. Na tym ekranie dotknięcie górnej połowy wraca do prognozy, a dolnej na ekran główny.
- Na ekranie wyświetlana jest instrukcja połączenia i adres konfiguracyjny (192.168.4.1).

<img width="353" height="600" alt="20261211_191323" src="https://github.com/user-attachments/assets/41ce4f7e-c1d9-4319-b517-71e4ca1cd4ef" />

Ekran kalendarza:

<img width="338" height="600" alt="kalendarz" src="docs/kalendarz.jpg" />

Zegar analogowy (krótkie dotknięcie prawej połowy pola z zegarem i datą):

<img width="338" height="600" alt="zegar analogowy" src="docs/zegar_analog.jpg" />

### 4) Obsługa dotyku (FT6236 i XPT2046)
Typ dotyku wybiera się raz w pliku `src/settings.h` (to ustawienie kompilacji, nie zmienia się razem z siecią Wi‑Fi):

```cpp
#define TOUCH_TYPE TOUCH_FT6236   // lub TOUCH_XPT2046, lub TOUCH_NONE
```

| Wartość | Opis |
|---|---|
| `TOUCH_FT6236` | domyślnie, dotyk pojemnościowy na I2C (oryginalny zestaw ThingPulse Color Kit Grande) |
| `TOUCH_XPT2046` | dotyk rezystancyjny na SPI (np. moduł ILI9488 3.5" z dotykiem) |
| `TOUCH_NONE` | bez dotyku, portal ustawień otwiera się tylko przyciskiem BOOT |

**XPT2046 – kalibracja:** przy pierwszym uruchomieniu ekran prosi o dotknięcie zaznaczonych rogów. Wynik zapisuje się w pamięci flash, więc kalibracja jest jednorazowa (powtórzy się po zmianie `TFT_ROTATION`). Jeśli dotyku fizycznie nie ma, przytrzymaj BOOT podczas komunikatu „Touch calibration” – kalibracja zostanie pominięta. Nową kalibrację przy każdym starcie wymusisz przez `TOUCH_CALIBRATE_ON_BOOT true`. Odkomentowanie `TOUCH_DEBUG` wypisuje współrzędne dotyku w monitorze szeregowym.

**XPT2046 – podłączenie do ESP32** (dotyk współdzieli linie SPI z wyświetlaczem, osobny jest tylko `T_CS`):

| Pin modułu | GPIO ESP32 |
|---|---|
| T_IRQ | niepodłączony |
| T_DO | 19 (MISO) |
| T_DIN | 18 (MOSI) |
| T_CS | 21 (`TOUCH_CS`) |
| T_CLK | 5 (SCLK) |
| SDO(MISO) | niepodłączony |
| LED | 32 |
| SCK | 5 |
| SDI(MOSI) | 18 |
| DC | 2 |
| RESET | 4 |
| CS | 15 |
| GND / VCC | GND / 3.3V |



<img width="650" height="400" alt="schemat" src="https://github.com/user-attachments/assets/3eafecab-6c6d-4574-a16e-5219712949bd" />


Piny SDA/SCL (GPIO23/22) dotyczą wyłącznie FT6236.

### 5) Lokalizacja: miasto po nazwie albo ID
- W oryginale używany był głównie stały ID lokalizacji.
- Tutaj działa zarówno:
  - ID miasta (np. `3101950`),
  - jak i nazwa miasta (np. `Bytom,PL`) — z poprawnym kodowaniem URL.

### 6) Dostosowanie językowe i wizualne pod PL
- Zmieniono język danych pogodowych na polski.
- Spolszczono etykiety dni tygodnia i nazwy związane z astronomią.
- Dodano font z obsługą polskich znaków (ą, ć, ę, ł, ń, ó, ś, ź, ż), dzięki czemu teksty mogą być wyświetlane bez transliteracji.
- Wprowadzono drobne poprawki w UI (kolory i czytelność wybranych elementów).
- Długie opisy pogody (np. „Intensywne, przelotne opady śniegu”) automatycznie zmniejszają czcionkę (z 24 do min. 14), aby zmieściły się na ekranie bez obcinania.

### 7) Aktualizacja ustawień projektu i zależności
- Zmieniono część wersji bibliotek/platformy w `platformio.ini`.
- Naprawiono GitHub Actions (CI): runner `ubuntu-24.04`, Python 3.11, nowsze wersje akcji oraz biblioteka `ESP8266 Weather Station` w wersji `~2.3.0`.
- Dodano rekomendacje rozszerzeń VS Code oraz opcjonalne pliki pomocnicze (`.optional`).
- Naprawiono restartowanie urządzenia przy słabym sygnale Wi‑Fi: biblioteka pogodowa restartowała ESP, gdy odpowiedź serwera trwała dłużej niż 10 s. Skrypt `patch_libs.py` (uruchamiany automatycznie przy kompilacji) zamienia restart na porzucenie odpowiedzi i wydłuża limit do 30 s.
- Naprawiono awarię zegara, gdy czas z NTP nie jest jeszcze dostępny (np. brak odpowiedzi serwera przy starcie).
- Uporządkowano część plików tłumaczeń (usunięto nieużywane warianty).

## Efekt końcowy

W porównaniu do oryginału projekt jest bardziej „użytkowy”:
- łatwiejszy do uruchomienia bez grzebania w kodzie,
- wygodniejszy w utrzymaniu (zmiana ustawień z poziomu portalu),
- lepiej dopasowany do polskiego użytkownika i lokalnych danych pogodowych.




Pozdrawiam

Andrzej Jaroszuk.

