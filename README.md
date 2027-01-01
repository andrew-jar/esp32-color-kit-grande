# ESP32 Weather Station Touch

Dotykowa stacja pogodowa na ESP32 z kolorowym wyświetlaczem 3,5" (ILI9488). Pokazuje zegar z datą, bieżącą pogodę, prognozę, jakość powietrza, kalendarz z imieninami i świętami, zegar analogowy i zegar nocny. Wi‑Fi, klucz API OpenWeatherMap i lokalizację ustawia się w portalu konfiguracyjnym na urządzeniu, bez edycji kodu.

Projekt bazuje na oryginalnym repozytorium ThingPulse (`esp32-weather-station-touch`), ale został dostosowany pod wygodniejszą konfigurację, polskie realia i codzienne użycie.

<img height="400" alt="ekran główny" src="https://github.com/user-attachments/assets/aa2769f7-0438-4d12-9646-dc85d3ba7035" />
<img height="400" alt="menu" src="docs/menu.jpg" />
<img height="400" alt="prognoza" src="docs/prognoza.jpg" />
<img height="400" alt="zegar nocny" src="docs/zegar_nocny.jpg" />

> Zdjęcia ekranów używane w tym opisie znajdują się w katalogu [`docs/`](docs/).

## Funkcje
- bieżąca pogoda i prognoza 4‑dniowa z OpenWeatherMap, wykresy prognozy temperatury i ciśnienia oraz historia ostatnich 3 dni (zapisywana w pamięci flash),
- jakość powietrza (PM2.5, PM10, NO2, O3, SO2) z podpowiedzią, czy wietrzyć i iść na spacer,
- „Szczegóły i astronomia”: temperatura odczuwalna, porywy wiatru, długość dnia, faza Księżyca,
- kalendarz z polskimi świętami i imieninami, zegar analogowy, zegar nocny i przyciemnianie o ustawionych godzinach,
- menu z kafelkami (kalendarz, zegar, powietrze, szczegóły, wykresy, ustawienia, pomoc, o programie) otwierane dotknięciem ekranu głównego,
- ekran ustawień i pomocy na samym urządzeniu,
- wersje językowe PL / EN / DE (`LANGUAGE_*` w `settings.h`),
- obudowa do wydruku 3D (katalog [`case/`](case/)).

## Sprzęt
- ESP32 (płytka `esp-wrover-kit` z PSRAM) i wyświetlacz ILI9488 3,5" SPI,
- dotyk pojemnościowy FT6236 (zestaw ThingPulse Color Kit Grande) albo rezystancyjny XPT2046, patrz sekcja „Obsługa dotyku”,
- własne darmowe konto i klucz API [OpenWeatherMap](https://docs.thingpulse.com/how-tos/openweathermap-key/).

## Szybki start

### Wariant A: gotowe pliki (bez kompilacji)
Z zakładki [Releases](https://github.com/andrew-jar/esp32-color-kit-grande/releases) pobierz wszystkie pliki wydania do jednego katalogu: `bootloader.bin`, `partitions.bin`, `boot_app0.bin`, `firmware.bin`, `littlefs.bin` (grafiki), `esptool.exe` oraz `flash.bat`. Uwaga: `firmware.bin` jest zbudowany dla jednego typu dotyku (patrz opis wydania), a przy innym dotyku trzeba skompilować program samodzielnie (wariant B).

1. Podłącz ESP32 kablem USB i uruchom `flash.bat`. Skrypt pokaże listę dostępnych portów COM: wpisz numer portu płytki (np. `5`) lub `X`, aby wyjść. Jeśli zawiesi się na „Connecting...”, przytrzymaj przycisk BOOT.
2. Dalej przejdź do kroku 4 poniżej (portal Wi‑Fi).

Skrypt wgrywa pliki pod te adresy (to samo możesz zrobić ręcznie przez `esptool`):

| Adres | Plik |
|---|---|
| `0x1000` | `bootloader.bin` |
| `0x8000` | `partitions.bin` |
| `0xe000` | `boot_app0.bin` |
| `0x10000` | `firmware.bin` |
| `0x210000` | `littlefs.bin` |

Zapisane dane Wi‑Fi, klucz API i kalibracja dotyku (pamięć NVS pod `0x9000`) przy aktualizacji zostają, ale `littlefs.bin` kasuje zapisaną historię pogody.

### Wariant B: kompilacja ze źródeł
1. Sklonuj repozytorium i otwórz je w VS Code z rozszerzeniem PlatformIO (środowisko `thingpulse-color-kit-grande`).
2. W `src/settings.h` ustaw typ dotyku: `TOUCH_TYPE` (`TOUCH_FT6236`, `TOUCH_XPT2046` albo `TOUCH_NONE`) oraz język (`LANGUAGE_PL` / `LANGUAGE_EN` / `LANGUAGE_DE`). W razie potrzeby zmień też `TIMEZONE` i `DISPLAYED_LOCATION_NAME`. Piny wyświetlacza są w `platformio.ini`.
3. Wgraj program (**Upload**) oraz system plików z grafikami z katalogu `data/` (**Upload Filesystem Image**). Biblioteka pogodowa jest łatana automatycznie podczas kompilacji ([`patch_libs.py`](patch_libs.py)). Uwaga: „Upload Filesystem Image” kasuje zapisaną historię pogody.
4. Przy pierwszym uruchomieniu (brak zapisanej sieci) urządzenie otworzy portal: połącz się z siecią `ESP-METEO-SETUP` (hasło `meteo1234`, zmienisz je w `settings.h`), otwórz `http://192.168.4.1` i wpisz dane Wi‑Fi, klucz API OpenWeatherMap oraz miasto (np. `Bytom,PL`) lub ID miasta.
5. Przy dotyku XPT2046 ekran poprosi o kalibrację: dotknij zaznaczonych rogów.
6. Portal otworzysz później przytrzymaniem przycisku BOOT (2 s) lub ekranu (5 s), albo z ustawień („Wi‑Fi i klucz API”).

## Co zostało zmienione względem oryginału

### 1) Konfiguracja przeniesiona z kodu do pamięci urządzenia
- Usunięto konieczność wpisywania SSID/hasła Wi‑Fi oraz API key OpenWeatherMap bezpośrednio w plikach źródłowych.
- Dodano trwały zapis konfiguracji w NVS (Preferences), dzięki czemu ustawienia pozostają po restarcie.

### 2) Dodany portal konfiguracyjny (WiFiManager)
- Gdy urządzenie nie może połączyć się z Wi‑Fi (lub na żądanie użytkownika), uruchamiany jest portal konfiguracji.
- W portalu można ustawić:
  - dane sieci Wi‑Fi,
  - klucz API OpenWeatherMap,
  - lokalizację (nazwa miasta lub ID miasta OpenWeatherMap).

Gdy chcesz zmienić dane:

<img height="600" alt="start wifi" src="docs/start_wifi.jpg" />


<img height="600" alt="ustawienia portalu" src="docs/portal_ustawienia.jpg" />


<img width="515" height="600" alt="2026-12-10_093957" src="https://github.com/user-attachments/assets/7fc62d7b-88bd-4282-a523-dc7285943018" />


### 3) Tryb „konfiguracja z przycisku lub ekranu”
- Dodano obsługę długiego przytrzymania (2 s) przycisku BOOT, które otwiera portal ustawień w dowolnym momencie.
- Jeśli włączony jest dotyk, portal otwiera także przytrzymanie ekranu przez 5 s (`TOUCH_SETTINGS_HOLD_MS`); po 1 s ekran podpowiada „Trzymaj dalej: portal Wi‑Fi”. Krótkie dotknięcie (do 1 s, `TOUCH_TAP_MAX_MS`) na ekranie głównym:

| Pole ekranu głównego | Krótkie dotknięcie |
|---|---|
| prognoza 4 dni | odświeżenie pogody (nie częściej niż co 10 s, `TOUCH_REFRESH_COOLDOWN_MS`) |
| każde inne miejsce | **menu** z kafelkami |

- **Menu:** osiem kafelków z ikoną i podpisem: **Kalendarz**, **Zegar** (analogowy), **Powietrze**, **Szczegóły** (i astronomia), **Wykresy**, **Ustawienia**, **Pomoc** i **O programie**. Dotknięcie kafelka otwiera ekran, a dotknięcie poza kafelkami wraca na ekran główny. Z ekranów otwartych z menu dotknięcie wraca do menu (kalendarz: środek ekranu, wykresy: dolna połowa). Menu i ekrany z niego (oprócz zegara analogowego, zegara nocnego i ustawień) wracają same na ekran główny po minucie bez dotyku (`MENU_IDLE_MS`).
- **Ekran ustawień** (kafelek „Ustawienia”; zapisywane w pamięci urządzenia, przetrwają restart):
  - **jasność** – suwak: dotknij paska albo przeciągnij po nim palcem, 5 poziomów, zmienia się na bieżąco (tylko gdy w `platformio.ini` jest zdefiniowane `TFT_BL`),
  - **przyciemnianie** – jasność spada do minimum między wybranymi godzinami i minutami; dotknięcie wiersza otwiera edytor czasu `HH:MM` (strzałki góra/dół dla godzin i minut, też tylko z `TFT_BL`),
  - **zegar nocny** – osobny czas od–do (`HH:MM`), patrz niżej,
  - **jednostki** – °C, m/s albo °F, mph; po powrocie pogoda jest pobierana ponownie, a historia jest zawsze przechowywana w °C,
  - **częstotliwość aktualizacji** pogody – 20, 30 lub 60 min,
  - **kalibracja dotyku** – tylko XPT2046, z pytaniem o potwierdzenie,
  - **Wi‑Fi i klucz API** – otwiera portal konfiguracyjny.
  
  Gdy lista się nie mieści (np. przy włączonych godzinach), przewija się ją **szerokim paskiem przy prawej krawędzi**: dotknij go albo przeciągnij po nim palcem (jasny suwak pokazuje miejsce na liście). Dzięki temu przewijanie nie zmienia przypadkiem żadnego ustawienia. Na dole przycisk „Wstecz” wraca do menu.
- **Zegar nocny:** w ustawionym przedziale czasu (domyślnie `23:00–06:00`), gdy przez 30 s nikt nie dotyka ekranu, ekran główny zamienia się w duży, biały zegar cyfrowy z datą na czarnym tle, bez pogody. Dotknięcie pokazuje zwykłe ekrany na 30 s (pierwsze dotknięcie tylko „budzi” ekran i niczego nie klika), potem zegar wraca sam, a poza zakresem czasu ekran wraca do normalnego trybu. Dane pogodowe i historia odświeżają się w tle bez ekranu startowego, więc wyświetlacz się nie rozświetla; przy błędzie zostają poprzednie dane. Przyciemnianie i zegar nocny działają niezależnie i można je łączyć.
- **Jakość powietrza:** kafelek „Powietrze” otwiera ekran z danymi z OpenWeatherMap Air Pollution API (ten sam klucz, lokalizacja z bieżącej pogody; dane modelowe, nie pomiar z czujnika): poziom ogólny w kolorze oraz paski ze skalą dla **PM2.5**, **PM10**, **NO2**, **O3** i **SO2** (µg/m³, biały znacznik pokazuje wartość). Poziom (od „Bardzo dobra” do „Bardzo zła”) wynika z najgorszego ze wskaźników według polskiej skali GIOŚ, a na jego podstawie ekran podpowiada, czy **wietrzyć** i czy iść na **spacer**. Dotknięcie w dowolnym miejscu wraca do menu.
- **Szczegóły i astronomia:** sekcja „Pogoda” (temperatura odczuwalna, wiatr z porywami, ciśnienie ze zmianą w ostatnich 3 h, widoczność i zachmurzenie, punkt rosy), sekcja „Słońce i Księżyc” (długość dnia, zmiana od wczoraj i od najkrótszego/najdłuższego dnia, faza i oświetlenie Księżyca, dni do najbliższej pełni i nowiu) oraz jednozdaniowe podsumowanie (np. silne porywy, odczuwalnie znacznie zimniej) i, na dole, godzinę ostatniej aktualizacji oraz czas do następnej. Wartości są liczone z danych OpenWeatherMap i z historii ciśnienia; porywy wiatru dodaje łatka biblioteki (`patch_libs.py`). Dotknięcie w dowolnym miejscu wraca do menu.
- **Pomoc:** kafelek „Pomoc” otwiera przewijaną listę (pasek po prawej, jak w ustawieniach) w kilku grupach: ekran główny, wykresy i kalendarz, ustawienia i listy, przytrzymanie oraz objaśnienie symboli ekranu jakości powietrza (PM2.5, PM10, NO2, O3, SO2). Dotknięcie poza paskiem wraca do menu.
- Okno „O programie” (kafelek w menu) pokazuje nazwę i wersję, autora (`AUTHOR_NAME`), informację o oryginale ThingPulse, **kod QR z linkiem do repozytorium** (`PROJECT_URL`) oraz dane urządzenia: adres IP, siłę sygnału Wi‑Fi, czas ostatniej i następnej aktualizacji oraz czas pracy. Dotknięcie w dowolnym miejscu wraca do menu.
- **Kreska aktualizacji:** przy samym dolnym brzegu ekranu głównego widać cienką kreskę, która od ostatniej aktualizacji pogody powoli wypełnia się od lewej do prawej. Pełna kreska oznacza, że zaraz nastąpi następna aktualizacja (interwał ustawia się w ustawieniach: 20, 30 lub 60 min), więc widać, że urządzenie nie „wisi”, tylko czeka. Kolor kreski pokazuje stan: niebieskozielony – wszystko w porządku, **pomarańczowy** – ostatnia próba pobrania danych się nie udała, **czerwony** – dane są starsze niż dwa interwały. Położenie kreski to stała `UPDATE_BAR_Y` w `main.cpp`, gdyby obudowa zasłaniała brzeg ekranu.
- **Brak internetu lub błąd pobierania:** po pierwszym udanym pobraniu aktualizacje działają w tle, bez ekranu startowego. Gdy pobranie się nie uda, na ekranie zostają ostatnie dane, a ponowna próba następuje po 2 min (po 1 min przy braku Wi‑Fi). Gdy dane są starsze niż dwa interwały, żółty opis pogody zamienia się na pomarańczowy napis „Dane z 09:42” (z datą, jeśli to nie dziś). W trakcie pracy utrata Wi‑Fi nie otwiera portalu konfiguracyjnego, tylko urządzenie łączy się ponownie w tle. Po starcie (np. po zaniku prądu, gdy router jeszcze się uruchamia) urządzenie próbuje połączyć się z zapisaną siecią trzy razy po 20 s, zanim otworzy portal. Czas „ostatniej aktualizacji” w „O programie” i w „Szczegółach” to czas ostatniego **udanego** pobrania.
- Przycisk BOOT: przytrzymanie 2 s i puszczenie otwiera portal ustawień Wi‑Fi, a przy dotyku XPT2046 przytrzymanie **5 s** uruchamia kalibrację dotyku (ratunek, gdy dotyk przestał trafiać w przyciski). Ekran na bieżąco podpowiada, co zrobi puszczenie przycisku („Puść = portal Wi‑Fi, trzymaj dalej = kalibracja”, po 5 s „Puść = kalibracja dotyku”).
- Kalendarz pokazuje bieżący miesiąc z podświetlonym dzisiejszym dniem (poniedziałek jako pierwszy dzień tygodnia, sobota i niedziela w tych samych kolorach co data). W wersji polskiej (`LANGUAGE_PL`) **święta państwowe są czerwone** (stałe daty i ruchome liczone od Wielkanocy, a od 2025 r. także Wigilia), a pod siatką widać **dzisiejsze imieniny** (wszystkie imiona z tabeli `namedays_pl.h` w dwóch liniach: pierwsze dwa z etykietą „Imieniny:”, reszta niżej) i nazwę święta. Dotknięcie górnej części ekranu przechodzi do poprzedniego miesiąca, dolnej do następnego, a środkowej wraca do menu.
- **Zegar analogowy:** kafelek „Zegar” otwiera pełnoekranową tarczę ze wskazówkami godzin, minut i sekund oraz datą. Czas pochodzi z NTP, a dotknięcie w dowolnym miejscu wraca do menu.
- Ekran „Prognoza 3-dniowa” (kafelek „Wykresy”) z wykresami temperatury i ciśnienia (24 punkty co 3 h, `CHART_FORECAST_POINTS`) ma automatyczną skalę osi Y i nazwy dni na osi X. Na nim dotknięcie górnej połowy otwiera ekran „Ostatnie 3 dni”, a dolnej wraca do menu.
- Ekran „Ostatnie 3 dni” pokazuje zapisaną historię temperatury i ciśnienia z bieżącej pogody (próbka co aktualizację, nie częściej niż co 10 min). Historia jest zapisywana w pamięci flash (LittleFS, plik `/history.bin`), więc przetrwa zanik zasilania. Zwykłe wgranie programu jej nie kasuje, ale „Upload Filesystem Image” tak. Przerwy w danych dłuższe niż 2 h (np. wyłączone urządzenie) nie są łączone linią. Na tym ekranie dotknięcie górnej połowy wraca do prognozy, a dolnej do menu.
- Na ekranie wyświetlana jest instrukcja połączenia i adres konfiguracyjny (192.168.4.1).

<img height="600" alt="prognoza" src="docs/prognoza.jpg" />

Ekran kalendarza (z imieninami i świętami):

<img height="600" alt="kalendarz" src="docs/kalendarz.jpg" />

Menu (dotknięcie ekranu głównego):

<img height="600" alt="menu" src="docs/menu.jpg" />

Zegar analogowy (kafelek „Zegar” w menu):

<img height="600" alt="zegar analogowy" src="docs/zegar_analog.jpg" />

Ekran ustawień (kafelek „Ustawienia” w menu):

<img height="600" alt="ustawienia" src="docs/ustawienia.jpg" />

Edytor czasu `HH:MM` (np. „Zegar od”, strzałki góra/dół dla godzin i minut):

<img height="600" alt="ustawienia – zegar od" src="docs/ustawienia_zegar_od.jpg" />

Ekran „Pomoc” (kafelek „Pomoc” w menu):

<img height="600" alt="gesty i pomoc" src="docs/pomoc.jpg" />

Jakość powietrza (kafelek „Powietrze” w menu):

<img height="600" alt="jakość powietrza" src="docs/powietrze.jpg" />

Szczegóły i astronomia (kafelek „Szczegóły” w menu):

<img height="600" alt="szczegóły i astronomia" src="docs/szczegoly.jpg" />

Zegar nocny (w ustawionych godzinach, po 30 s bez dotyku):

<img height="600" alt="zegar nocny" src="docs/zegar_nocny.jpg" />

#### Najnowsze zmiany (v1.2.2 → v1.10.0)
- **1.3.0** – ekran „Gesty / Pomoc” w ustawieniach oraz przewijanie listy ustawień.
- **1.3.1** – podpowiedzi przy przytrzymaniu BOOT: po 2 s „Puść = portal Wi‑Fi”, po 5 s „Puść = kalibracja dotyku”.
- **1.3.2** – ekran pomocy w grupach, podpowiedzi BOOT także zaraz po starcie (można wtedy od razu uruchomić kalibrację), polskie komunikaty startowe i podpowiedź przytrzymania.
- **1.4.0 – 1.4.2** – zegar nocny (osobne godziny, zegar cyfrowy z datą, dotknięcie na 30 s, ciche odświeżanie danych); dotychczasowy „Tryb nocny” nazywa się teraz „Przyciemnianie”; zegar jest biały.
- **1.5.0** – ekran „Jakość powietrza” (PM2.5, PM10, AQI, rady dotyczące wietrzenia i spaceru); dotknięcie pola pogody bieżącej podzielone na ikonę (powietrze) i resztę (wykresy).
- **1.5.1** – jakość powietrza: paski dla PM2.5, PM10, NO2, O3 i SO2, poziom ogólny z najgorszego wskaźnika, mniejsze „Wietrzenie” i „Spacer”.
- **1.6.0** – szeroki pasek przewijania przy prawej krawędzi w ustawieniach i w pomocy (koniec przypadkowych zmian ustawień przy przewijaniu); w „Gesty / Pomoc” objaśnienie symboli jakości powietrza.
- **1.6.1 – 1.6.2** – równe odliczanie sekund (zegar analogowy rysuje datę raz na dobę, zegar główny odświeża się także w trakcie rysowania ekranu).
- **1.7.0** – ekran „Szczegóły i astronomia” (wejście z ekranu jakości powietrza: góra/dół), porywy wiatru w łatce biblioteki.
- **1.7.1** – cienka kreska przy dolnym brzegu ekranu głównego rośnie od lewej do prawej aż do następnej aktualizacji pogody; czas ostatniej i następnej aktualizacji w „Szczegółach” i w „O programie”.
- **1.8.0** – lepsza obsługa braku pogody: aktualizacje w tle ze starymi danymi na ekranie, kolor kreski pokazuje błąd, „Dane z …” zamiast opisu przy bardzo starych danych, ponowne łączenie z Wi‑Fi bez portalu w trakcie pracy, trzy próby połączenia po starcie.
- **1.8.1** – poprawka: nieudane pobranie (np. router już działa, ale internet jeszcze nie) nie jest już uznawane za udane i nie zapisuje starych danych do historii.
- **1.9.0** – edytor czasu `HH:MM` dla „Przyciemnij od/do” i „Zegar od/do” (strzałki góra/dół dla godzin i minut), zakresy przyciemniania i zegara nocnego działają teraz z dokładnością do minut; odświeżony wygląd ekranu edytora.
- **1.9.1** – poprawka zegara nocnego: po zmianie daty (np. o północy) dolna linia z nazwą dnia i datą nie zostawia już „duchów” starego napisu.
- **1.10.0** – menu z ośmioma kafelkami (kalendarz, zegar, powietrze, szczegóły, wykresy, ustawienia, pomoc, o programie) otwierane dotknięciem ekranu głównego; dotknięcie prognozy 4‑dniowej nadal odświeża pogodę, a poprzednie skróty (dotykanie zegara, ikony pogody, słońca i księżyca) zostały usunięte. Ekrany wracają do menu, a menu i ekrany z niego po 1 min bez dotyku wracają na ekran główny. Ekrany „Powietrze” i „Szczegóły” nie są już połączone dotknięciem górnej połowy, oba otwiera się z menu, a dotknięcie wraca do menu. Z ustawień usunięto wiersz „Gesty / Pomoc” i przycisk „O programie” (są w menu), a ekran pomocy został uproszczony.
- Szybki start: gotowe pliki do wgrania (`esptool.exe` i `flash.bat`) w zakładce Releases.

### 4) Obsługa dotyku (FT6236 i XPT2046)
Typ dotyku wybiera się raz w pliku `src/settings.h` (to ustawienie kompilacji, nie zmienia się razem z siecią Wi‑Fi):

```cpp
#define TOUCH_TYPE TOUCH_FT6236   // lub TOUCH_XPT2046, lub TOUCH_NONE
```

| Wartość | Opis |
|---|---|
| `TOUCH_FT6236` | dotyk pojemnościowy na I2C (oryginalny zestaw ThingPulse Color Kit Grande) |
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
- Naprawiono restartowanie urządzenia przy słabym sygnale Wi‑Fi: biblioteka pogodowa restartowała ESP, gdy odpowiedź serwera trwała dłużej niż 10 s. Skrypt [`patch_libs.py`](patch_libs.py) jest podpięty w `platformio.ini` (`extra_scripts = pre:patch_libs.py`) i **przy każdej kompilacji automatycznie łata bibliotekę** pogodową w `.pio/libdeps` (bez ręcznych kroków; zmiany nie trafiają do repozytorium, a po ponownym pobraniu biblioteki łatka nakłada się od nowa). Zamienia `ESP.restart()` na porzucenie odpowiedzi, wydłuża limit do 30 s i dodaje porywy wiatru (`windGust`).
- Naprawiono awarię zegara, gdy czas z NTP nie jest jeszcze dostępny (np. brak odpowiedzi serwera przy starcie).
- Uporządkowano część plików tłumaczeń (usunięto nieużywane warianty).

### 8) Obudowa (druk 3D)
W katalogu [`case/`](case/) są pliki STL obudowy do wydruku, zaprojektowanej pod wyświetlacz 3,5" ILI9488 z dotykiem:
- `9488_obudowa_bezotworu.stl` – część przednia z oknem na ekran,
- `9488_tył.stl` – tył obudowy.

<img height="400" alt="obudowa" src="case/9488_obudowa_bezotworu.jpg" />

Przed drukiem sprawdź wymiary modułu wyświetlacza, bo różne egzemplarze 3,5" mają trochę inne płytki.

## Efekt końcowy

W porównaniu do oryginału projekt jest bardziej „użytkowy”:
- łatwiejszy do uruchomienia bez grzebania w kodzie,
- wygodniejszy w utrzymaniu (zmiana ustawień z poziomu portalu),
- lepiej dopasowany do polskiego użytkownika i lokalnych danych pogodowych.




Pozdrawiam

Andrzej Jaroszuk.

