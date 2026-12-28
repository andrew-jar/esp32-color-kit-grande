#pragma once

#include <Arduino.h>

// Supported languages: https://openweathermap.org/current#multi
const String OPEN_WEATHER_MAP_LANGUAGE = "en";

const String WEEKDAYS[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};
const String WEEKDAYS_ABBR[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};

const String SUN_MOON_LABEL[] = {"Sun", "Moon"};
const String MOON_PHASES[] = {"New Moon", "Waxing Crescent", "First Quarter", "Waxing Gibbous",
                              "Full Moon", "Waning Gibbous", "Third quarter", "Waning Crescent"};

const String CHART_TITLE = "3-day forecast";
const String CHART_HISTORY_TITLE = "Last 3 days";
const String CHART_TEMPERATURE = "Temperature";
const String CHART_PRESSURE = "Pressure";
const String CHART_HINT_FORECAST = "Top: history | Bottom: back";
const String CHART_HINT_HISTORY = "Top: forecast | Bottom: back";
const String CHART_NO_DATA = "No data yet";

const String MONTHS[] = {"January", "February", "March", "April", "May", "June",
                         "July", "August", "September", "October", "November", "December"};
const String CALENDAR_HINT = "Top/Bottom: month | Middle: back";

const String ABOUT_TITLE = "About";
const String ABOUT_AUTHOR = "Author";
const String ABOUT_BASED_ON = "Based on ThingPulse (MIT)";
const String ABOUT_LAST_UPDATE = "Updated";
const String ABOUT_UPTIME = "Uptime";
const String ABOUT_HINT = "Touch to go back";
const String CLOCK_HINT = "Touch to go back";

const String SETTINGS_TITLE = "Settings";
const String SETTINGS_BRIGHTNESS = "Brightness";
const String SETTINGS_NIGHT_MODE = "Dimming";
const String SETTINGS_NIGHT_FROM = "Dim from";
const String SETTINGS_NIGHT_TO = "Dim to";
const String SETTINGS_CLOCK_MODE = "Night clock";
const String SETTINGS_CLOCK_FROM = "Clock from";
const String SETTINGS_CLOCK_TO = "Clock to";
const String SETTINGS_UNITS = "Units";
const String SETTINGS_UNITS_METRIC = "°C, m/s";
const String SETTINGS_UNITS_IMPERIAL = "°F, mph";
const String SETTINGS_INTERVAL = "Update";
const String SETTINGS_CALIBRATION = "Touch calibration";
const String SETTINGS_WIFI = "Wi-Fi and API key";
const String SETTINGS_HELP = "Gestures / Help";
const String SETTINGS_ON = "On";
const String SETTINGS_OFF = "Off";
const String SETTINGS_RUN = "Run";
const String SETTINGS_OPEN = "Open";
const String SETTINGS_SAVE = "Save";
const String SETTINGS_BACK = "Back";
const String CALIBRATION_QUESTION = "Calibrate touch?";
const String CALIBRATION_INFO = "You will touch four corners";
const String CALIBRATION_YES = "Yes";
const String CALIBRATION_NO = "Cancel";
const String BOOT_HINT_PORTAL = "Release = Wi-Fi portal";
const String BOOT_HINT_KEEP = "keep holding = calibration";
const String BOOT_HINT_CALIBRATION = "Release = touch calibration";
const String HOLD_HINT = "Keep holding: Wi-Fi portal";
const String START_HINT_TOUCH = "Hold BOOT 2 s or the screen 5 s";
const String START_HINT_BOOT = "Hold BOOT 2 s";
const String START_HINT_SETTINGS = "to open the settings";
const String HELP_TITLE = "Gestures / Help";
const String HELP_TEXT[] = {
  "Main screen", "",
  "Clock, left side", "calendar",
  "Clock, right side", "analog clock",
  "Weather icon", "air quality",
  "Temperature, wind", "charts",
  "4 day forecast", "refresh weather",
  "Sun / moon", "settings",
  "Charts and calendar", "",
  "Chart, top", "other chart",
  "Chart, bottom", "back",
  "Calendar, top / bottom", "month",
  "Calendar, middle", "back",
  "Air and details", "",
  "Screen, top", "other screen",
  "Screen, bottom", "back",
  "Settings and lists", "",
  "Settings row", "touch to change",
  "Bar on the right", "scrolls the list",
  "Hold", "",
  "Screen, 5 s", "Wi-Fi portal",
  "BOOT, 2 s", "Wi-Fi portal",
  "BOOT, 5 s", "touch calibration",
  "Air quality", "",
  "PM2.5", "dust up to 2.5 µm",
  "PM10", "dust up to 10 µm",
  "NO2", "nitrogen dioxide",
  "O3", "ozone",
  "SO2", "sulphur dioxide"
};
const uint8_t HELP_ITEM_COUNT = sizeof(HELP_TEXT) / sizeof(HELP_TEXT[0]) / 2;

const String AIR_TITLE = "Air quality";
const String AIR_NO_DATA = "No data";
const String AIR_LEVEL_NAMES[] = {"Very good", "Good", "Moderate", "Sufficient", "Bad", "Very bad"};
const String AIR_VENTILATION = "Ventilating";
const String AIR_WALK = "Walk";
const String AIR_YES = "yes";
const String AIR_SHORT = "briefly";
const String AIR_NO = "no";
const String AIR_LIMIT = "limit";
const String AIR_SOURCE = "Data: OpenWeatherMap, Polish GIOS scale";
const String AIR_HINT = "Top: details | Bottom: back";

const String DETAILS_TITLE = "Details and astronomy";
const String DETAILS_HINT = "Top: air quality | Bottom: back";
const String DETAILS_WEATHER = "Weather";
const String DETAILS_FEELS = "Feels like";
const String DETAILS_WIND = "Wind (gusts)";
const String DETAILS_PRESSURE = "Pressure";
const String DETAILS_VISIBILITY_CLOUDS = "Visibility / clouds";
const String DETAILS_DEW_POINT = "Dew point";
const String DETAILS_SUN_MOON = "Sun and Moon";
const String DETAILS_DAY_LENGTH = "Day length";
const String DETAILS_DAY_CHANGE = "Change since yesterday";
const String DETAILS_SINCE_SHORTEST = "Since the shortest day";
const String DETAILS_SINCE_LONGEST = "Since the longest day";
const String DETAILS_MOON = "Moon";
const String DETAILS_FULL_MOON = "Next full moon";
const String DETAILS_NEW_MOON = "Next new moon";
const String DETAILS_TODAY = "today";
const String DETAILS_IN = "in ";
const String DETAILS_DAY = " day";
const String DETAILS_DAYS = " days";
const String DETAILS_SOON = "soon";
const String DATA_FROM = "Data from";
const String DETAILS_UPDATED = "Updated";
const String DETAILS_NEXT = "next";
const String ABOUT_NEXT_UPDATE = "Next update";
const String SUMMARY_GUSTS = "Strong wind gusts";
const String SUMMARY_WIND = "Strong wind";
const String SUMMARY_COLDER = "Feels much colder";
const String SUMMARY_WARMER = "Feels much warmer";
const String SUMMARY_LOW_VISIBILITY = "Poor visibility";
const String SUMMARY_PRESSURE_DROP = "Pressure falling fast";
const String SUMMARY_PRESSURE_RISE = "Pressure rising fast";
const String SUMMARY_FROST = "Freezing";
const String SUMMARY_CALM = "No big surprises";