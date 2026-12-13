// SPDX-FileCopyrightText: 2023 ThingPulse Ltd., https://thingpulse.com
// SPDX-License-Identifier: MIT

#pragma once




// ****************************************************************************
// User settings
// ****************************************************************************
// Language selection (exactly one should be enabled)
#define LANGUAGE_PL
// #define LANGUAGE_EN
// #define LANGUAGE_DE

#if defined(LANGUAGE_PL)
  #include "translations/texts_pl.h"
#elif defined(LANGUAGE_EN)
  #include "translations/texts_en.h"
#elif defined(LANGUAGE_DE)
  #include "translations/texts_de.h"
#else
  #error "Select language in settings.h (LANGUAGE_PL / LANGUAGE_EN / LANGUAGE_DE)"
#endif

// WiFi credentials, OpenWeatherMap API key and location are NOT stored in the code: they are entered
// in the WiFiManager configuration portal and stored in flash (see connectivity.h).
// API key: https://docs.thingpulse.com/how-tos/openweathermap-key/
// Location: a city name ("Bytom,PL") or an OpenWeatherMap city ID (the number at the end of
// https://openweathermap.org/city/3101950). It can be changed any time in the portal.

// Configuration portal (access point opened when there is no WiFi or on button request)
#define CONFIG_AP_NAME "ESP-METEO-SETUP"
#define CONFIG_AP_PASSWORD "meteo1234" // at least 8 characters, or "" for an open AP
#define CONFIG_PORTAL_TIMEOUT_SECONDS 180
// Hold this button (CONFIG_BUTTON_HOLD_MS = 2 s) to open the portal at any time. GPIO0 is the BOOT button on most ESP32 boards
// (it can't be held *during reset*, that enters flash mode - press it after the board started).
#define CONFIG_BUTTON_PIN 0
#define CONFIG_BUTTON_HOLD_MS 2000
// Touch screen: hold it for TOUCH_SETTINGS_HOLD_MS (5 s) to open the portal. A short tap (up to TOUCH_TAP_MAX_MS = 1 s)
// on the main screen opens the calendar (clock), the forecast charts (current weather), refreshes the weather (4 day
// forecast) or opens the about screen (sun and moon), see ZONE_*_Y in main.cpp. Refresh taps are ignored for
// TOUCH_REFRESH_COOLDOWN_MS after the last refresh to save API calls.
#define TOUCH_TAP_MAX_MS 1000
#define TOUCH_SETTINGS_HOLD_MS 5000
#define TOUCH_REFRESH_COOLDOWN_MS 10000
// holding the clock area of the main screen for this long opens the analog clock (it replaces the settings hold there)
#define TOUCH_CLOCK_HOLD_MS 2000

// timezone Europe/Zurich as per https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"

#define UPDATE_INTERVAL_MINUTES 20

// uncomment to get "08/23/2022 02:55:02 pm" instead of "23.08.2022 14:55:02"
// #define DATE_TIME_FORMAT_US

// values in metric or imperial system?
bool IS_METRIC = true;

const String DISPLAYED_LOCATION_NAME = "Bytom";



// ****************************************************************************
// System settings - do not modify unless you understand what you are doing!
// ****************************************************************************
typedef struct RectangleDef {
  uint16_t x;
  uint16_t y;
  uint16_t width;
  uint16_t height;
} RectangleDef;

typedef struct DayForecast {
  float minTemp;
  float maxTemp;
  int conditionCode;
  int conditionHour;
  int day;
} DayForecast;

RectangleDef timeSpritePos = {0, 0, 320, 88};

const String WIND_ICON_NAMES[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};

// average approximation for the actual length of the synodic month
const double LUNAR_MONTH = 29.530588853;
const uint8_t NUMBER_OF_MOON_IMAGES = 32;

// 2: portrait, on/off switch right side -> 0/0 top left
// 3: landscape, on/off switch at the top -> 0/0 top left
#define TFT_ROTATION 2//2
// all other TFT_xyz flags are defined in platformio.ini as PIO build flags

// Touch screen type, set here (not in the portal; the portal only holds what changes with the network):
// TOUCH_FT6236  = capacitive on I2C (ThingPulse Color Kit Grande)
// TOUCH_XPT2046 = resistive on SPI (wiring in platformio.ini, TFT_eSPI's driver), calibrated on the first start
// TOUCH_NONE    = no touch, the settings portal is then opened with the BOOT button only
#define TOUCH_NONE 0
#define TOUCH_FT6236 1
#define TOUCH_XPT2046 2
#define TOUCH_TYPE TOUCH_XPT2046

// XPT2046 only: on the first start (or after TFT_ROTATION changes) the display asks to touch the marked corners. The
// result is saved in flash (NVS), so this happens only once. Set to true to force a new calibration at every boot.
#define TOUCH_CALIBRATE_ON_BOOT false
// uncomment to log the touch coordinates to the serial monitor
// #define TOUCH_DEBUG

// FT6236 only
// 0: portrait, on/off switch right side -> 0/0 top left
// 1: landscape, on/off switch at the top -> 0/0 top left
#define TOUCH_ROTATION 0
#define TOUCH_SENSITIVITY 40
#define TOUCH_SDA 23
#define TOUCH_SCL 22
// Initial LCD Backlight brightness
#define TFT_LED_BRIGHTNESS 200

// the medium blue in the TP logo is 0x0067B0 which converts to 0x0336 in 16bit RGB565
#define TFT_TP_BLUE 0x0336

// format specifiers: https://cplusplus.com/reference/ctime/strftime/
#ifdef DATE_TIME_FORMAT_US
  int timePosX = 29;
  #define UI_DATE_FORMAT "%m/%d/%Y"
  #define UI_TIME_FORMAT "%I:%M:%S %P"
  #define UI_TIME_FORMAT_NO_SECONDS "%I:%M %P"
  #define UI_TIMESTAMP_FORMAT (UI_DATE_FORMAT + " " + UI_TIME_FORMAT)
#else
  int timePosX = 68;
  #define UI_DATE_FORMAT "%d.%m.%Y"
  #define UI_TIME_FORMAT "%H:%M:%S"
  #define UI_TIME_FORMAT_NO_SECONDS "%H:%M"
  #define UI_TIMESTAMP_FORMAT (UI_DATE_FORMAT + " " + UI_TIME_FORMAT)
#endif

#define SYSTEM_TIMESTAMP_FORMAT "%Y-%m-%d %H:%M:%S"

// every 3h (UTC), we need all to be able to calculate daily min/max temperatures
const uint8_t forecastHoursUtc[] = {0, 3, 6, 9, 12, 15, 18, 21};
// 5 day / 3 hour forecast data => 8 forecasts/day => 40 total
#define NUMBER_OF_FORECASTS 40
#define NUMBER_OF_DAY_FORECASTS 4
// 3 days of 3-hourly forecasts shown on the chart screen (must not exceed NUMBER_OF_FORECASTS)
#define CHART_FORECAST_POINTS 24
// History of the current weather shown on the second chart screen: it covers HISTORY_DAYS days, a sample is stored at
// most every HISTORY_MIN_INTERVAL_SECONDS (the weather is refreshed every UPDATE_INTERVAL_MINUTES)
#define HISTORY_DAYS 3
#define HISTORY_MIN_INTERVAL_SECONDS 600
#define HISTORY_MAX_SAMPLES (HISTORY_DAYS * 24 * 3600 / HISTORY_MIN_INTERVAL_SECONDS)
// a gap between two samples longer than this (e.g. the device was off) is not connected by a line
#define HISTORY_MAX_GAP_SECONDS 7200
// horizontal shift of the whole chart screen in pixels (negative = left); the display has ~6.5 px/mm
#define CHART_OFFSET_X -6

#define APP_NAME "ESP32 Weather Station Touch"
#define VERSION "1.1.2"
// shown on the "about" screen, the URL also as a QR code
#define AUTHOR_NAME "Andrzej Jaroszuk"
#define PROJECT_URL "https://github.com/andrew-jar/esp32-color-kit-grande"
