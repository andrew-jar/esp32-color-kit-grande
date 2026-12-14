#pragma once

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

const String ABOUT_SETTINGS_BUTTON = "Settings";
const String SETTINGS_TITLE = "Settings";
const String SETTINGS_BRIGHTNESS = "Brightness";
const String SETTINGS_NIGHT_MODE = "Night mode";
const String SETTINGS_NIGHT_FROM = "Night from";
const String SETTINGS_NIGHT_TO = "Night to";
const String SETTINGS_UNITS = "Units";
const String SETTINGS_UNITS_METRIC = "°C, m/s";
const String SETTINGS_UNITS_IMPERIAL = "°F, mph";
const String SETTINGS_INTERVAL = "Update";
const String SETTINGS_CALIBRATION = "Touch calibration";
const String SETTINGS_WIFI = "Wi-Fi and API key";
const String SETTINGS_ON = "On";
const String SETTINGS_OFF = "Off";
const String SETTINGS_RUN = "Run";
const String SETTINGS_OPEN = "Open";
const String SETTINGS_BACK = "Back";
const String CALIBRATION_QUESTION = "Calibrate touch?";
const String CALIBRATION_INFO = "You will touch four corners";
const String CALIBRATION_YES = "Yes";
const String CALIBRATION_NO = "Cancel";
const String BOOT_HINT = "Release: Wi-Fi | hold 5 s: calibration";