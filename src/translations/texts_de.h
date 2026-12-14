#pragma once

// Supported languages: https://openweathermap.org/current#multi
// Language: german
const String OPEN_WEATHER_MAP_LANGUAGE = "de";

const String WEEKDAYS[] = {"Sonntag", "Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag"};
const String WEEKDAYS_ABBR[] = {"SO", "MO", "DI", "MI", "DO", "FR", "SA"};

const String SUN_MOON_LABEL[] = {"Sonne", "Mond"};
const String MOON_PHASES[] = {"Neumond", "zunehmender Sichelmond", "zunehmendes Viertel", "zunehmender Mond",
                              "Vollmond", "abnehmender Mond", "abnehmendes Viertel", "abnehmender Sichelmond"};

const String CHART_TITLE = "3-Tage-Prognose";
const String CHART_HISTORY_TITLE = "Letzte 3 Tage";
const String CHART_TEMPERATURE = "Temperatur";
const String CHART_PRESSURE = "Luftdruck";
const String CHART_HINT_FORECAST = "Oben: Verlauf | Unten: zurück";
const String CHART_HINT_HISTORY = "Oben: Prognose | Unten: zurück";
const String CHART_NO_DATA = "Noch keine Daten";

const String MONTHS[] = {"Januar", "Februar", "März", "April", "Mai", "Juni",
                         "Juli", "August", "September", "Oktober", "November", "Dezember"};
const String CALENDAR_HINT = "Oben/Unten: Monat | Mitte: zurück";

const String ABOUT_TITLE = "Über";
const String ABOUT_AUTHOR = "Autor";
const String ABOUT_BASED_ON = "Basiert auf ThingPulse (MIT)";
const String ABOUT_LAST_UPDATE = "Aktualisiert";
const String ABOUT_UPTIME = "Laufzeit";
const String ABOUT_HINT = "Tippen zum Zurückkehren";
const String CLOCK_HINT = "Tippen zum Zurückkehren";

const String ABOUT_SETTINGS_BUTTON = "Einstellungen";
const String SETTINGS_TITLE = "Einstellungen";
const String SETTINGS_BRIGHTNESS = "Helligkeit";
const String SETTINGS_NIGHT_MODE = "Nachtmodus";
const String SETTINGS_NIGHT_FROM = "Nacht ab";
const String SETTINGS_NIGHT_TO = "Nacht bis";
const String SETTINGS_UNITS = "Einheiten";
const String SETTINGS_UNITS_METRIC = "°C, m/s";
const String SETTINGS_UNITS_IMPERIAL = "°F, mph";
const String SETTINGS_INTERVAL = "Aktualisierung";
const String SETTINGS_CALIBRATION = "Touch-Kalibrierung";
const String SETTINGS_WIFI = "WLAN und API-Schlüssel";
const String SETTINGS_ON = "An";
const String SETTINGS_OFF = "Aus";
const String SETTINGS_RUN = "Starten";
const String SETTINGS_OPEN = "Öffnen";
const String SETTINGS_BACK = "Zurück";
const String CALIBRATION_QUESTION = "Touch kalibrieren?";
const String CALIBRATION_INFO = "Vier Ecken berühren";
const String CALIBRATION_YES = "Ja";
const String CALIBRATION_NO = "Abbrechen";
const String BOOT_HINT = "Loslassen: WLAN | 5 s halten: Kalibrierung";