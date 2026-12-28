#pragma once

#include <Arduino.h>

// Supported languages: https://openweathermap.org/current#multi
const String OPEN_WEATHER_MAP_LANGUAGE = "pl";

const String WEEKDAYS[] = {"Niedziela", "Poniedziałek", "Wtorek", "Środa", "Czwartek", "Piątek", "Sobota"};
const String WEEKDAYS_ABBR[] = {"NIE", "PON", "WTO", "ŚRO", "CZW", "PIĄ", "SOB"};

const String SUN_MOON_LABEL[] = {"Słońce", "Księżyc"};
const String MOON_PHASES[] = {"Nów", "Sierp przybywający", "Pierwsza kwadra", "Garb przybywający",
                              "Pełnia", "Garb ubywający", "Ostatnia kwadra", "Sierp ubywający"};

const String CHART_TITLE = "Prognoza 3-dniowa";
const String CHART_HISTORY_TITLE = "Ostatnie 3 dni";
const String CHART_TEMPERATURE = "Temperatura";
const String CHART_PRESSURE = "Ciśnienie";
const String CHART_HINT_FORECAST = "Góra: historia | Dół: powrót";
const String CHART_HINT_HISTORY = "Góra: prognoza | Dół: powrót";
const String CHART_NO_DATA = "Brak danych";

const String MONTHS[] = {"Styczeń", "Luty", "Marzec", "Kwiecień", "Maj", "Czerwiec",
                         "Lipiec", "Sierpień", "Wrzesień", "Październik", "Listopad", "Grudzień"};
const String CALENDAR_HINT = "Góra/Dół: miesiąc | Środek: powrót";

const String ABOUT_TITLE = "O programie";
const String ABOUT_AUTHOR = "Autor";
const String ABOUT_BASED_ON = "Na bazie ThingPulse (MIT)";
const String ABOUT_LAST_UPDATE = "Aktualizacja";
const String ABOUT_UPTIME = "Czas pracy";
const String ABOUT_HINT = "Dotknij, aby wrócić";
const String CLOCK_HINT = "Dotknij, aby wrócić";

const String SETTINGS_TITLE = "Ustawienia";
const String SETTINGS_BRIGHTNESS = "Jasność";
const String SETTINGS_NIGHT_MODE = "Przyciemnianie";
const String SETTINGS_NIGHT_FROM = "Przyciemnij od";
const String SETTINGS_NIGHT_TO = "Przyciemnij do";
const String SETTINGS_CLOCK_MODE = "Zegar nocny";
const String SETTINGS_CLOCK_FROM = "Zegar od";
const String SETTINGS_CLOCK_TO = "Zegar do";
const String SETTINGS_UNITS = "Jednostki";
const String SETTINGS_UNITS_METRIC = "°C, m/s";
const String SETTINGS_UNITS_IMPERIAL = "°F, mph";
const String SETTINGS_INTERVAL = "Aktualizacja";
const String SETTINGS_CALIBRATION = "Kalibracja dotyku";
const String SETTINGS_WIFI = "Wi-Fi i klucz API";
const String SETTINGS_HELP = "Gesty / Pomoc";
const String SETTINGS_ON = "Wł.";
const String SETTINGS_OFF = "Wył.";
const String SETTINGS_RUN = "Uruchom";
const String SETTINGS_OPEN = "Otwórz";
const String SETTINGS_SAVE = "Zapisz";
const String SETTINGS_BACK = "Wstecz";
const String CALIBRATION_QUESTION = "Skalibrować dotyk?";
const String CALIBRATION_INFO = "Dotkniesz czterech rogów";
const String CALIBRATION_YES = "Tak";
const String CALIBRATION_NO = "Anuluj";
const String BOOT_HINT_PORTAL = "Puść = portal Wi-Fi";
const String BOOT_HINT_KEEP = "trzymaj dalej = kalibracja";
const String BOOT_HINT_CALIBRATION = "Puść = kalibracja dotyku";
const String HOLD_HINT = "Trzymaj dalej: portal Wi-Fi";
const String START_HINT_TOUCH = "Przytrzymaj BOOT 2 s lub ekran 5 s";
const String START_HINT_BOOT = "Przytrzymaj BOOT 2 s";
const String START_HINT_SETTINGS = "aby wejść do ustawień";
const String HELP_TITLE = "Gesty / Pomoc";
const String HELP_TEXT[] = {
  "Ekran główny", "",
  "Zegar, lewa strona", "kalendarz",
  "Zegar, prawa strona", "zegar analogowy",
  "Ikona pogody", "jakość powietrza",
  "Temperatura i wiatr", "wykresy",
  "Prognoza 4 dni", "odśwież pogodę",
  "Słońce / księżyc", "ustawienia",
  "Wykresy i kalendarz", "",
  "Wykres, góra", "drugi wykres",
  "Wykres, dół", "powrót",
  "Kalendarz, góra / dół", "miesiąc",
  "Kalendarz, środek", "powrót",
  "Powietrze i szczegóły", "",
  "Ekran, góra", "drugi ekran",
  "Ekran, dół", "powrót",
  "Ustawienia i listy", "",
  "Wiersz ustawień", "dotknij, by zmienić",
  "Pasek po prawej", "przewija listę",
  "Przytrzymanie", "",
  "Ekran, 5 s", "portal Wi-Fi",
  "BOOT, 2 s", "portal Wi-Fi",
  "BOOT, 5 s", "kalibracja dotyku",
  "Jakość powietrza", "",
  "PM2.5", "pył do 2,5 µm",
  "PM10", "pył do 10 µm",
  "NO2", "dwutlenek azotu",
  "O3", "ozon",
  "SO2", "dwutlenek siarki"
};
const uint8_t HELP_ITEM_COUNT = sizeof(HELP_TEXT) / sizeof(HELP_TEXT[0]) / 2;

const String AIR_TITLE = "Jakość powietrza";
const String AIR_NO_DATA = "Brak danych";
const String AIR_LEVEL_NAMES[] = {"Bardzo dobra", "Dobra", "Umiarkowana", "Dostateczna", "Zła", "Bardzo zła"};
const String AIR_VENTILATION = "Wietrzenie";
const String AIR_WALK = "Spacer";
const String AIR_YES = "tak";
const String AIR_SHORT = "krótko";
const String AIR_NO = "nie";
const String AIR_LIMIT = "ogranicz";
const String AIR_SOURCE = "Dane: OpenWeatherMap, skala GIOŚ";
const String AIR_HINT = "Góra: szczegóły | Dół: powrót";

const String DETAILS_TITLE = "Szczegóły i astronomia";
const String DETAILS_HINT = "Góra: powietrze | Dół: powrót";
const String DETAILS_WEATHER = "Pogoda";
const String DETAILS_FEELS = "Odczuwalna";
const String DETAILS_WIND = "Wiatr (porywy)";
const String DETAILS_PRESSURE = "Ciśnienie";
const String DETAILS_VISIBILITY_CLOUDS = "Widoczność / chmury";
const String DETAILS_DEW_POINT = "Punkt rosy";
const String DETAILS_SUN_MOON = "Słońce i Księżyc";
const String DETAILS_DAY_LENGTH = "Długość dnia";
const String DETAILS_DAY_CHANGE = "Zmiana od wczoraj";
const String DETAILS_SINCE_SHORTEST = "Od najkrótszego dnia";
const String DETAILS_SINCE_LONGEST = "Od najdłuższego dnia";
const String DETAILS_MOON = "Księżyc";
const String DETAILS_FULL_MOON = "Najbliższa pełnia";
const String DETAILS_NEW_MOON = "Najbliższy nów";
const String DETAILS_TODAY = "dziś";
const String DETAILS_IN = "za ";
const String DETAILS_DAY = " dzień";
const String DETAILS_DAYS = " dni";
const String DETAILS_SOON = "za chwilę";
const String DATA_FROM = "Dane z";
const String DETAILS_UPDATED = "Aktualizacja";
const String DETAILS_NEXT = "następna";
const String ABOUT_NEXT_UPDATE = "Następna aktualizacja";
const String SUMMARY_GUSTS = "Silne porywy wiatru";
const String SUMMARY_WIND = "Silny wiatr";
const String SUMMARY_COLDER = "Odczuwalnie znacznie zimniej";
const String SUMMARY_WARMER = "Odczuwalnie znacznie cieplej";
const String SUMMARY_LOW_VISIBILITY = "Słaba widoczność";
const String SUMMARY_PRESSURE_DROP = "Szybki spadek ciśnienia";
const String SUMMARY_PRESSURE_RISE = "Szybki wzrost ciśnienia";
const String SUMMARY_FROST = "Mróz";
const String SUMMARY_CALM = "Bez większych zaskoczeń";
