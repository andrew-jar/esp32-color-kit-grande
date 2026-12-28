#pragma once

#include <Arduino.h>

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

const String SETTINGS_TITLE = "Einstellungen";
const String SETTINGS_BRIGHTNESS = "Helligkeit";
const String SETTINGS_NIGHT_MODE = "Abdunkeln";
const String SETTINGS_NIGHT_FROM = "Abdunkeln ab";
const String SETTINGS_NIGHT_TO = "Abdunkeln bis";
const String SETTINGS_CLOCK_MODE = "Nachtuhr";
const String SETTINGS_CLOCK_FROM = "Nachtuhr ab";
const String SETTINGS_CLOCK_TO = "Nachtuhr bis";
const String SETTINGS_UNITS = "Einheiten";
const String SETTINGS_UNITS_METRIC = "°C, m/s";
const String SETTINGS_UNITS_IMPERIAL = "°F, mph";
const String SETTINGS_INTERVAL = "Aktualisierung";
const String SETTINGS_CALIBRATION = "Touch-Kalibrierung";
const String SETTINGS_WIFI = "WLAN und API-Schlüssel";
const String SETTINGS_HELP = "Gesten / Hilfe";
const String SETTINGS_ON = "An";
const String SETTINGS_OFF = "Aus";
const String SETTINGS_RUN = "Starten";
const String SETTINGS_OPEN = "Öffnen";
const String SETTINGS_SAVE = "Speichern";
const String SETTINGS_BACK = "Zurück";
const String CALIBRATION_QUESTION = "Touch kalibrieren?";
const String CALIBRATION_INFO = "Vier Ecken berühren";
const String CALIBRATION_YES = "Ja";
const String CALIBRATION_NO = "Abbrechen";
const String BOOT_HINT_PORTAL = "Loslassen = WLAN-Portal";
const String BOOT_HINT_KEEP = "weiter halten = Kalibrierung";
const String BOOT_HINT_CALIBRATION = "Loslassen = Touch-Kalibrierung";
const String HOLD_HINT = "Weiter halten: WLAN-Portal";
const String START_HINT_TOUCH = "BOOT 2 s oder Display 5 s halten";
const String START_HINT_BOOT = "BOOT 2 s halten";
const String START_HINT_SETTINGS = "für die Einstellungen";
const String HELP_TITLE = "Gesten / Hilfe";
const String HELP_TEXT[] = {
  "Hauptbildschirm", "",
  "Uhr, linke Seite", "Kalender",
  "Uhr, rechte Seite", "Analoguhr",
  "Wettersymbol", "Luftqualität",
  "Temperatur, Wind", "Diagramme",
  "4-Tage-Vorhersage", "Wetter laden",
  "Sonne / Mond", "Einstellungen",
  "Diagramme und Kalender", "",
  "Diagramm, oben", "anderes Diagramm",
  "Diagramm, unten", "zurück",
  "Kalender, oben / unten", "Monat",
  "Kalender, Mitte", "zurück",
  "Luft und Details", "",
  "Bildschirm, oben", "anderer Bildschirm",
  "Bildschirm, unten", "zurück",
  "Einstellungen, Listen", "",
  "Einstellungszeile", "tippen = ändern",
  "Leiste rechts", "scrollt die Liste",
  "Halten", "",
  "Display, 5 s", "WLAN-Portal",
  "BOOT, 2 s", "WLAN-Portal",
  "BOOT, 5 s", "Touch-Kalibrierung",
  "Luftqualität", "",
  "PM2.5", "Staub bis 2,5 µm",
  "PM10", "Staub bis 10 µm",
  "NO2", "Stickstoffdioxid",
  "O3", "Ozon",
  "SO2", "Schwefeldioxid"
};
const uint8_t HELP_ITEM_COUNT = sizeof(HELP_TEXT) / sizeof(HELP_TEXT[0]) / 2;

const String AIR_TITLE = "Luftqualität";
const String AIR_NO_DATA = "Keine Daten";
const String AIR_LEVEL_NAMES[] = {"Sehr gut", "Gut", "Mäßig", "Ausreichend", "Schlecht", "Sehr schlecht"};
const String AIR_VENTILATION = "Lüften";
const String AIR_WALK = "Spaziergang";
const String AIR_YES = "ja";
const String AIR_SHORT = "kurz";
const String AIR_NO = "nein";
const String AIR_LIMIT = "einschränken";
const String AIR_SOURCE = "Daten: OpenWeatherMap, polnische GIOS-Skala";
const String AIR_HINT = "Oben: Details | Unten: zurück";

const String DETAILS_TITLE = "Details und Astronomie";
const String DETAILS_HINT = "Oben: Luftqualität | Unten: zurück";
const String DETAILS_WEATHER = "Wetter";
const String DETAILS_FEELS = "Gefühlt";
const String DETAILS_WIND = "Wind (Böen)";
const String DETAILS_PRESSURE = "Luftdruck";
const String DETAILS_VISIBILITY_CLOUDS = "Sicht / Wolken";
const String DETAILS_DEW_POINT = "Taupunkt";
const String DETAILS_SUN_MOON = "Sonne und Mond";
const String DETAILS_DAY_LENGTH = "Tageslänge";
const String DETAILS_DAY_CHANGE = "Änderung seit gestern";
const String DETAILS_SINCE_SHORTEST = "Seit dem kürzesten Tag";
const String DETAILS_SINCE_LONGEST = "Seit dem längsten Tag";
const String DETAILS_MOON = "Mond";
const String DETAILS_FULL_MOON = "Nächster Vollmond";
const String DETAILS_NEW_MOON = "Nächster Neumond";
const String DETAILS_TODAY = "heute";
const String DETAILS_IN = "in ";
const String DETAILS_DAY = " Tag";
const String DETAILS_DAYS = " Tagen";
const String DETAILS_SOON = "gleich";
const String DATA_FROM = "Daten von";
const String DETAILS_UPDATED = "Aktualisiert";
const String DETAILS_NEXT = "nächste";
const String ABOUT_NEXT_UPDATE = "Nächste Aktualisierung";
const String SUMMARY_GUSTS = "Starke Windböen";
const String SUMMARY_WIND = "Starker Wind";
const String SUMMARY_COLDER = "Gefühlt deutlich kälter";
const String SUMMARY_WARMER = "Gefühlt deutlich wärmer";
const String SUMMARY_LOW_VISIBILITY = "Schlechte Sicht";
const String SUMMARY_PRESSURE_DROP = "Luftdruck fällt schnell";
const String SUMMARY_PRESSURE_RISE = "Luftdruck steigt schnell";
const String SUMMARY_FROST = "Frost";
const String SUMMARY_CALM = "Keine großen Überraschungen";