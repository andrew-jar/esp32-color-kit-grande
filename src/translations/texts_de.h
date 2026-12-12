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