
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


### 3) Tryb „konfiguracja z przycisku”
- Dodano obsługę długiego przytrzymania przycisku BOOT, które otwiera portal ustawień w dowolnym momencie.
- Na ekranie wyświetlana jest instrukcja połączenia i adres konfiguracyjny (192.168.4.1).

### 4) Lokalizacja: miasto po nazwie albo ID
- W oryginale używany był głównie stały ID lokalizacji.
- Tutaj działa zarówno:
  - ID miasta (np. `3101950`),
  - jak i nazwa miasta (np. `Bytom,PL`) — z poprawnym kodowaniem URL.

### 5) Dostosowanie językowe i wizualne pod PL
- Zmieniono język danych pogodowych na polski.
- Spolszczono etykiety dni tygodnia i nazwy związane z astronomią.
- Dodano font z obsługą polskich znaków (ą, ć, ę, ł, ń, ó, ś, ź, ż), dzięki czemu teksty mogą być wyświetlane bez transliteracji.
- Wprowadzono drobne poprawki w UI (kolory i czytelność wybranych elementów).

### 6) Aktualizacja ustawień projektu i zależności
- Zmieniono część wersji bibliotek/platformy w `platformio.ini`.
- Dodano rekomendacje rozszerzeń VS Code oraz opcjonalne pliki pomocnicze (`.optional`).
- Uporządkowano część plików tłumaczeń (usunięto nieużywane warianty).

## Efekt końcowy

W porównaniu do oryginału projekt jest bardziej „użytkowy”:
- łatwiejszy do uruchomienia bez grzebania w kodzie,
- wygodniejszy w utrzymaniu (zmiana ustawień z poziomu portalu),
- lepiej dopasowany do polskiego użytkownika i lokalnych danych pogodowych.




Pozdrawiam

Andrzej Jaroszuk.

