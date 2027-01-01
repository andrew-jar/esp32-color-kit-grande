// SPDX-FileCopyrightText: 2023 ThingPulse Ltd., https://thingpulse.com
// SPDX-License-Identifier: MIT

#include <LittleFS.h>
#include <qrcode.h>

#include <OpenFontRender.h>
#include <TJpg_Decoder.h>

#include "fonts/open-sans-pl.h"
#include "GfxUi.h"

#include <JsonListener.h>
#include <OpenWeatherMapCurrent.h>
#include <OpenWeatherMapForecast.h>
#include <SunMoonCalc.h>
#include <TaskScheduler.h>

#include "config.h"
#include "connectivity.h"
#include "display.h"
#include "persistence.h"
#include "settings.h"
#include "app_settings.h"
#include "history.h"
#include "air_quality.h"
#ifdef LANGUAGE_PL
#include "polish_calendar.h"
#endif
#include "util.h"



// ----------------------------------------------------------------------------
// Globals
// ----------------------------------------------------------------------------
OpenFontRender ofr;
FT6236 ts = FT6236(TFT_HEIGHT, TFT_WIDTH);
TFT_eSPI tft = TFT_eSPI();
TFT_eSprite timeSprite = TFT_eSprite(&tft);
GfxUi ui = GfxUi(&tft, &ofr);

// time management variables
unsigned long lastTimeSyncMillis = 0;
unsigned long lastUpdateMillis = 0;
// the weather in memory comes from a successful request: it stays on the screen when later requests fail
bool weatherLoaded = false;
unsigned long lastSuccessMillis = 0;
time_t lastSuccessTime = 0;
// the last request failed (the data on the screen is older than it should be)
bool lastAttemptFailed = false;
// the main screen was drawn with the "data from ..." note instead of the weather description
bool staleShown = false;
// which screen is shown
enum Screen { SCREEN_MAIN, SCREEN_FORECAST, SCREEN_HISTORY, SCREEN_CALENDAR, SCREEN_ABOUT, SCREEN_ANALOG,
              SCREEN_SETTINGS, SCREEN_CONFIRM_CALIBRATION, SCREEN_HELP, SCREEN_NIGHT_CLOCK, SCREEN_AIR, SCREEN_DETAILS,
              SCREEN_TIME_EDITOR, SCREEN_MENU };
Screen currentScreen = SCREEN_MAIN;
// menu and the screens opened from it go back to the main screen when nothing is touched for this long (the analog
// clock, the night clock and the settings stay)
const unsigned long MENU_IDLE_MS = 60000;
unsigned long lastTouchMillis = 0;
// set when a setting needs fresh data (units): the weather is reloaded when the settings screen is left
bool settingsRefreshNeeded = false;
// touches are ignored until this time (the last tap of a calibration must not press a button)
unsigned long touchIgnoreUntil = 0;
// shown month of the calendar screen, in months from the current one
int calendarMonthOffset = 0;
// settings screen: height of a row and the first row shown (the list scrolls when it does not fit)
const int16_t SETTINGS_ROW_HEIGHT = 46;
int settingsScroll = 0;
enum TimeSettingTarget {
  TIME_SETTING_NONE,
  TIME_SETTING_NIGHT_FROM,
  TIME_SETTING_NIGHT_TO,
  TIME_SETTING_CLOCK_FROM,
  TIME_SETTING_CLOCK_TO
};
TimeSettingTarget timeSettingTarget = TIME_SETTING_NONE;
uint8_t timeSettingHour = 0;
uint8_t timeSettingMinute = 0;
// scrolling lists (settings, help): a wide strip at the right edge is the scroll bar, touching or dragging it scrolls;
// nothing else scrolls, so a row is never changed by accident. The content ends left of the strip.
const int16_t SCROLL_STRIP_X = 286;
const int16_t SCROLL_CONTENT_RIGHT = 278;
// help screen: first item shown
int helpScroll = 0;
// night clock: a touch shows the normal screens for this long, the clock returns when nothing is touched
const unsigned long NIGHT_CLOCK_WAKE_MS = 30000;
unsigned long nightClockWakeUntil = 0;
int nightClockLastMinute = -1;
String nightClockTimeShown = "";
String nightClockDateShown = "";

// analog clock screen: what is drawn at the moment, so that the hands can be erased before they are drawn again
const int16_t ANALOG_CENTER_Y = 185;
const int16_t ANALOG_RADIUS = 148;
int analogLastSecond = -1;
int analogLastMinute = -1;
int analogLastDay = -1;
float analogHourDegrees = 0;
float analogMinuteDegrees = 0;
float analogSecondDegrees = 0;
bool analogHandsDrawn = false;

// weekday colors, also used by the date on the main screen
const uint16_t COLOR_SATURDAY = TFT_CYAN;
const uint16_t COLOR_SUNDAY = 0xFB6C; // rgb(255, 110, 100)

// touch zones of the main screen (the separator lines are at y = 90, 230 and 355): the 4 day forecast refreshes the
// weather, a tap anywhere else opens the menu
const uint16_t ZONE_WEATHER_END_Y = 230;
const uint16_t ZONE_FORECAST_END_Y = 355;

const int16_t centerWidth = tft.width() / 2;

OpenWeatherMapCurrentData currentWeather;
OpenWeatherMapForecastData forecasts[NUMBER_OF_FORECASTS];

Scheduler scheduler;



// ----------------------------------------------------------------------------
// Function prototypes (declarations)
// ----------------------------------------------------------------------------
bool confirmTouchCalibration();
enum BootAction { BOOT_NONE, BOOT_PORTAL, BOOT_CALIBRATION };
BootAction waitBootButton();
BootAction configInputHeld(uint32_t touchHoldMs, uint32_t windowMs);
void runBootAction(BootAction action);
void checkConfigButton();
void checkTouch();
void openConfigPortal();
void drawMainScreen();
void drawForecastScreen();
void drawHistoryScreen();
void drawCalendarScreen();
void drawAboutScreen();
void drawAnalogClockScreen();
void updateAnalogClock();
void drawSettingsScreen();
void drawHelpScreen();
void drawAirScreen();
void drawDetailsScreen();
void drawNightClockScreen();
void updateNightClock();
void backgroundUpdate();
bool fetchWeather(bool showProgress);
bool nightClockActive();
void handleHelpDrag(uint16_t x, uint16_t y);
void drawCalibrationConfirmScreen();
void handleSettingsTap(uint16_t x, uint16_t y);
void handleSettingsDrag(uint16_t x, uint16_t y);
void drawTimeEditorScreen();
void drawMenuScreen();
void handleMenuTap(uint16_t x, uint16_t y);
void handleTimeEditorTap(uint16_t x, uint16_t y);
void handleCalibrationConfirmTap(uint16_t x, uint16_t y);
void applyBacklight();
void drawLineChart(int16_t top, const char *title, const uint32_t *times, const float *values, uint16_t count,
                   uint32_t xStart, uint32_t xEnd, uint32_t maxGapSeconds, uint16_t color);
void drawAstro();
void drawConfigPortalInfo(const char *apName, const char *apPassword);
void drawCurrentWeather();
void drawForecast();
void drawProgress(const char *text, int8_t percentage);
void drawTimeAndDate();
// the clock of the main screen: drawn again when the real second changes, also called between the steps of long
// drawing so that the seconds do not stand still until the screen is complete
time_t clockDrawnSecond = 0;
void refreshClock(bool force = false) {
  time_t nowSecond = time(nullptr);
  if (!force && nowSecond == clockDrawnSecond) return;
  clockDrawnSecond = nowSecond;
  drawTimeAndDate();
}

// A thin bar at the bottom edge of the main screen: it fills from left to right until the next weather update. Move it
// with UPDATE_BAR_Y if the case hides the edge of the display.
const int16_t UPDATE_BAR_X = 10;
const int16_t UPDATE_BAR_Y = 475;
const int16_t UPDATE_BAR_WIDTH = 295;
const int16_t UPDATE_BAR_HEIGHT = 2;
// the data is older than two update intervals: the requests keep failing
bool weatherDataStale() {
  return weatherLoaded && millis() - lastSuccessMillis > 2UL * appSettings.updateMinutes * 60UL * 1000UL;
}
void refreshUpdateBar(bool force = false) {
  static int drawnWidth = -1;
  static uint8_t drawnState = 255;
  if (currentScreen != SCREEN_MAIN || lastUpdateMillis == 0) return;
  unsigned long intervalMs = appSettings.updateMinutes * 60UL * 1000UL;
  unsigned long elapsed = millis() - lastUpdateMillis;
  int width = elapsed >= intervalMs ? UPDATE_BAR_WIDTH : (int)((uint64_t)elapsed * UPDATE_BAR_WIDTH / intervalMs);
  // blue-green = all right, orange = the last request failed, red = the data is much too old
  uint8_t state = weatherDataStale() ? 2 : (lastAttemptFailed ? 1 : 0);
  if (state != drawnState) {
    drawnState = state;
    force = true;
  }
  if (!force && width == drawnWidth) return;
  if (force || width < drawnWidth) {
    tft.fillRect(UPDATE_BAR_X, UPDATE_BAR_Y, UPDATE_BAR_WIDTH, UPDATE_BAR_HEIGHT, 0x2104);
  }
  uint16_t color = state == 2 ? tft.color565(210, 30, 30) : state == 1 ? tft.color565(210, 120, 0) : tft.color565(0, 120, 140);
  if (width > 0) tft.fillRect(UPDATE_BAR_X, UPDATE_BAR_Y, width, UPDATE_BAR_HEIGHT, color);
  drawnWidth = width;
}

// Minutes until the next weather update (rounded up), 0 when it is due
int minutesToNextUpdate() {
  unsigned long intervalMs = appSettings.updateMinutes * 60UL * 1000UL;
  unsigned long elapsed = millis() - lastUpdateMillis;
  if (lastUpdateMillis == 0 || elapsed >= intervalMs) return 0;
  return (int)((intervalMs - elapsed + 59999) / 60000);
}

// "in 12 min" for the text of the next update
String nextUpdateText() {
  int minutes = minutesToNextUpdate();
  if (minutes == 0) return DETAILS_SOON;
  return DETAILS_IN + String(minutes) + " min";
}
String getWeatherIconName(uint16_t id, bool today);
void initJpegDecoder();
void initOpenFontRender();
bool pushImageToTft(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap);
void syncTime();
void repaint();
void updateData(boolean updateProgressBar);
void scheduleRetry(unsigned long retryMs);





// ----------------------------------------------------------------------------
// setup() & loop()
// ----------------------------------------------------------------------------
void setup(void) {
  Serial.begin(115200);
  delay(1000);

  logBanner();
  logMemoryStats();

  loadConfig();
  loadAppSettings();
  pinMode(CONFIG_BUTTON_PIN, INPUT_PULLUP);

  initJpegDecoder();
  initTft(&tft);
  applyBacklight();
  timeSprite.createSprite(timeSpritePos.width, timeSpritePos.height);

  initFileSystem();
  loadHistory();
  initOpenFontRender();
  // after the fonts: the XPT2046 calibration prompt is drawn with them
  initTouchScreen(&ts, &tft, confirmTouchCalibration);
  logDisplayDebugInfo(&tft);

  scheduler.init();
}

void loop(void) {
  // update if
  // - never (successfully) updated before OR
  // - last sync too far back
  // (not while a setting is being edited)
  bool editingSettings = currentScreen == SCREEN_SETTINGS || currentScreen == SCREEN_CONFIRM_CALIBRATION;
  unsigned long updateIntervalMs = appSettings.updateMinutes * 60UL * 1000UL;
  if (weatherLoaded && lastTimeSyncMillis != 0 && lastUpdateMillis != 0) {
    // the data in memory stays on the screen: the update runs in the background and a failure keeps the old data
    if (!editingSettings && millis() - lastUpdateMillis > updateIntervalMs) backgroundUpdate();
  } else if (lastTimeSyncMillis == 0 ||
      lastUpdateMillis == 0 ||
      (!editingSettings && (millis() - lastUpdateMillis) > updateIntervalMs)) {
    // the analog clock stays on the screen after the update
    bool wasAnalogClock = currentScreen == SCREEN_ANALOG;
    unsigned long previousUpdateMillis = lastUpdateMillis;
    repaint();
    if (wasAnalogClock && lastUpdateMillis != previousUpdateMillis) drawAnalogClockScreen();
  }

  checkConfigButton();
  checkTouch();
  if (currentScreen == SCREEN_ANALOG) updateAnalogClock();

  // the menu and the screens opened from it return to the main screen when nothing is touched for a while
  if ((currentScreen == SCREEN_MENU || currentScreen == SCREEN_CALENDAR || currentScreen == SCREEN_FORECAST ||
       currentScreen == SCREEN_HISTORY || currentScreen == SCREEN_AIR || currentScreen == SCREEN_DETAILS ||
       currentScreen == SCREEN_HELP || currentScreen == SCREEN_ABOUT) &&
      millis() - lastTouchMillis > MENU_IDLE_MS) {
    drawMainScreen();
  }
  // the clock of the main screen follows the real second (a fixed 1 s task slowly drifts against it and repeats or
  // skips a second about once a minute)
  if (currentScreen == SCREEN_MAIN) {
    refreshClock();
    refreshUpdateBar();
    // the data became (or stopped being) much too old: the description line changes
    if (weatherDataStale() != staleShown) drawMainScreen();
  }

  // night clock: starts when the time is in the range and nothing was touched for a while, ends with the range
  if (currentScreen == SCREEN_NIGHT_CLOCK) {
    if (!nightClockActive()) drawMainScreen();
    else updateNightClock();
  } else if (lastUpdateMillis != 0 && !editingSettings && millis() >= nightClockWakeUntil && nightClockActive()) {
    drawNightClockScreen();
  }

#ifdef TFT_BL
  // the night mode starts and ends by the clock
  static unsigned long lastBacklightCheck = 0;
  if (millis() - lastBacklightCheck > 30000) {
    lastBacklightCheck = millis();
    applyBacklight();
  }
#endif

#ifdef TOUCH_DEBUG
  uint16_t touchX, touchY;
  if (readTouch(&ts, &tft, &touchX, &touchY)) {
    log_i("Touch coordinates: x=%d, y=%d", touchX, touchY);
    // Debouncing; avoid returning the same touch multiple times.
    delay(50);
  }
#endif
  scheduler.execute();
}



// ----------------------------------------------------------------------------
// Functions
// ----------------------------------------------------------------------------

// Returns what to do if the touch screen is held for touchHoldMs (the portal) or the BOOT button is pressed (see
// waitBootButton). A hold has to start within windowMs, once started it may continue beyond it.
BootAction configInputHeld(uint32_t touchHoldMs, uint32_t windowMs) {
  unsigned long start = millis();
  unsigned long touchSince = 0;
  uint16_t x, y;
  while (true) {
    unsigned long now = millis();
    if (digitalRead(CONFIG_BUTTON_PIN) == LOW) return waitBootButton();
    if (readTouch(&ts, &tft, &x, &y)) {
      if (touchSince == 0) touchSince = now;
    } else {
      touchSince = 0;
    }
    if (touchSince != 0 && now - touchSince >= touchHoldMs) return BOOT_PORTAL;
    if (now - start >= windowMs && touchSince == 0) return BOOT_NONE;
    delay(20);
  }
}

void openConfigPortal() {
  startWiFi(true, drawConfigPortalInfo);
  // refresh everything, using the (possibly changed) settings
  lastUpdateMillis = 0;
}

// The BOOT button is down: holding it for CONFIG_BUTTON_HOLD_MS and releasing opens the configuration portal. With an
// XPT2046 touch screen holding it for BOOT_CALIBRATION_HOLD_MS starts the touch calibration instead: the way out when the
// touch screen no longer reacts. While it is held the screen tells what releasing does. Without such a screen the portal
// opens as soon as the time is reached.
BootAction waitBootButton() {
  const unsigned long BOOT_CALIBRATION_HOLD_MS = 5000;
  unsigned long start = millis();
  // 0 = nothing shown, 1 = release opens the portal, 2 = release starts the calibration
  uint8_t hintStage = 0;
  while (digitalRead(CONFIG_BUTTON_PIN) == LOW) {
    unsigned long held = millis() - start;
    if (held >= CONFIG_BUTTON_HOLD_MS) {
      if (TOUCH_TYPE != TOUCH_XPT2046) return BOOT_PORTAL;
      uint8_t stage = held >= BOOT_CALIBRATION_HOLD_MS ? 2 : 1;
      if (stage != hintStage) {
        hintStage = stage;
        int16_t bottom = tft.height();
        tft.fillRect(0, bottom - 56, tft.width(), 56, TFT_BLACK);
        ofr.setFontSize(16);
        if (stage == 1) {
          ofr.cdrawString(BOOT_HINT_PORTAL.c_str(), centerWidth, bottom - 50, TFT_YELLOW, TFT_BLACK);
          ofr.cdrawString(BOOT_HINT_KEEP.c_str(), centerWidth, bottom - 28, TFT_LIGHTGREY, TFT_BLACK);
        } else {
          ofr.cdrawString(BOOT_HINT_CALIBRATION.c_str(), centerWidth, bottom - 40, TFT_GREEN, TFT_BLACK);
        }
      }
    }
    delay(20);
  }
  return hintStage == 2 ? BOOT_CALIBRATION : hintStage == 1 ? BOOT_PORTAL : BOOT_NONE;
}

void runBootAction(BootAction action) {
  if (action == BOOT_CALIBRATION) {
    recalibrateXpt2046(&tft);
    touchIgnoreUntil = millis() + 600;
    // the screen is redrawn from scratch
    lastUpdateMillis = 0;
  } else if (action == BOOT_PORTAL) {
    openConfigPortal();
  }
}

void checkConfigButton() {
  if (digitalRead(CONFIG_BUTTON_PIN) != LOW) return;
  runBootAction(waitBootButton());
}

// The five brightness levels as the duty cycle (0-255) of the backlight PWM; level 4 is the former fixed brightness.
const uint8_t BRIGHTNESS_DUTY[] = {20, 60, 110, 200, 255};

// True while the local time is between the two times (the range may pass midnight).
bool localTimeInRange(uint8_t fromHour, uint8_t fromMinute, uint8_t toHour, uint8_t toMinute) {
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) return false;
  struct tm local;
  localtime_r(&now, &local);
  uint16_t nowMinutes = local.tm_hour * 60 + local.tm_min;
  uint16_t from = fromHour * 60 + fromMinute;
  uint16_t to = toHour * 60 + toMinute;
  if (from == to) return false;
  if (from < to) return nowMinutes >= from && nowMinutes < to;
  return nowMinutes >= from || nowMinutes < to;
}

// True while the night mode is on and the local time is between nightFrom and nightTo.
bool nightModeActive() {
  return appSettings.nightMode &&
         localTimeInRange(appSettings.nightFrom, appSettings.nightFromMinute, appSettings.nightTo, appSettings.nightToMinute);
}

// True while the night clock is on and the local time is between clockFrom and clockTo.
bool nightClockActive() {
  return appSettings.nightClock &&
         localTimeInRange(appSettings.clockFrom, appSettings.clockFromMinute, appSettings.clockTo, appSettings.clockToMinute);
}

// Sets the backlight from the brightness setting (the lowest level at night). Without a backlight pin the display
// brightness is not controlled by the program.
void applyBacklight() {
#ifdef TFT_BL
  uint8_t level = nightModeActive() ? 1 : appSettings.brightness;
  ledcWrite(0, BRIGHTNESS_DUTY[level - 1]);
#endif
}

// Touch screen, evaluated without blocking. Main screen: a short tap on the 4 day forecast refreshes the weather, a tap
// anywhere else opens the menu (tiles for the calendar, analog clock, air quality, details, charts, settings, help and
// about screens; a tap outside the tiles goes back). Forecast chart: upper half = history chart, lower half = menu.
// History chart: upper half = forecast chart, lower half = menu. Air quality and details: upper half = the other one,
// lower half = menu. Calendar: upper third = previous month, middle third = menu, lower third = next month. Analog
// clock, about and help: back to the menu. Settings: the button at the bottom goes back to the menu. Settings and help:
// the strip at the right edge scrolls the list when it does not fit. A long hold (TOUCH_SETTINGS_HOLD_MS) opens the
// configuration portal.
void checkTouch() {
  const unsigned long MIN_TAP_MS = 40;       // shorter touches are noise
  const unsigned long RELEASE_DEBOUNCE_MS = 100; // the controller may drop out briefly during a press
  // a resistive screen often loses a held finger for a moment: during a hold such gaps don't count as a release
  const unsigned long HOLD_RELEASE_DEBOUNCE_MS = 400;
  const unsigned long HOLD_MIN_MS = 500;
  static unsigned long touchStart = 0;
  static unsigned long lastTouchSeen = 0;
  static uint16_t lastTouchX = 0;
  static uint16_t lastTouchY = 0;
  static bool hintShown = false;

  uint16_t x, y;
  unsigned long now = millis();
  if (now < touchIgnoreUntil) {
    touchStart = 0;
    hintShown = false;
    return;
  }
  if (readTouch(&ts, &tft, &x, &y)) {
    lastTouchSeen = now;
    lastTouchMillis = now;
    nightClockWakeUntil = now + NIGHT_CLOCK_WAKE_MS;
    lastTouchX = x;
    lastTouchY = y;
    if (touchStart == 0) touchStart = now;
    unsigned long held = now - touchStart;
    if (currentScreen == SCREEN_SETTINGS) handleSettingsDrag(x, y);
    if (currentScreen == SCREEN_HELP) handleHelpDrag(x, y);
    if (held >= TOUCH_SETTINGS_HOLD_MS) {
      touchStart = 0;
      hintShown = false;
      openConfigPortal();
    } else if (held > TOUCH_TAP_MAX_MS && !hintShown && lastUpdateMillis != 0 && currentScreen != SCREEN_SETTINGS &&
               currentScreen != SCREEN_HELP && currentScreen != SCREEN_TIME_EDITOR) {
      // too long for a tap: tell that holding opens the settings
      hintShown = true;
      ofr.setFontSize(16);
      ofr.cdrawString(HOLD_HINT.c_str(), centerWidth, tft.height() - 30, TFT_YELLOW, TFT_BLACK);
    }
    return;
  }

  if (touchStart == 0) return;
  bool holding = lastTouchSeen - touchStart > HOLD_MIN_MS;
  if (now - lastTouchSeen < (holding ? HOLD_RELEASE_DEBOUNCE_MS : RELEASE_DEBOUNCE_MS)) return;

  unsigned long held = lastTouchSeen - touchStart;
  touchStart = 0;
  if (hintShown) {
    hintShown = false;
    if (currentScreen == SCREEN_FORECAST) drawForecastScreen();
    else if (currentScreen == SCREEN_HISTORY) drawHistoryScreen();
    else if (currentScreen == SCREEN_CALENDAR) drawCalendarScreen();
    else if (currentScreen == SCREEN_ABOUT) drawAboutScreen();
    else if (currentScreen == SCREEN_ANALOG) drawAnalogClockScreen();
    else if (currentScreen == SCREEN_SETTINGS) drawSettingsScreen();
    else if (currentScreen == SCREEN_HELP) drawHelpScreen();
    else if (currentScreen == SCREEN_TIME_EDITOR) drawTimeEditorScreen();
    else if (currentScreen == SCREEN_NIGHT_CLOCK) drawNightClockScreen();
    else if (currentScreen == SCREEN_AIR) drawAirScreen();
    else if (currentScreen == SCREEN_DETAILS) drawDetailsScreen();
    else if (currentScreen == SCREEN_CONFIRM_CALIBRATION) drawCalibrationConfirmScreen();
    else if (currentScreen == SCREEN_MENU) drawMenuScreen();
    else drawMainScreen();
    return;
  }
  if (currentScreen == SCREEN_NIGHT_CLOCK) {
    // any tap wakes the display up: the normal screens are shown until nightClockWakeUntil
    if (held >= MIN_TAP_MS) {
      nightClockWakeUntil = millis() + NIGHT_CLOCK_WAKE_MS;
      drawMainScreen();
    }
    return;
  }
  if (held < MIN_TAP_MS || held > TOUCH_TAP_MAX_MS) return;

  bool upperHalf = lastTouchY < tft.height() / 2;
  if (currentScreen == SCREEN_FORECAST) {
    if (upperHalf) drawHistoryScreen();
    else drawMenuScreen();
  } else if (currentScreen == SCREEN_HISTORY) {
    if (upperHalf) drawForecastScreen();
    else drawMenuScreen();
  } else if (currentScreen == SCREEN_ABOUT) {
    drawMenuScreen();
  } else if (currentScreen == SCREEN_HELP) {
    // the scroll strip never goes back
    if (lastTouchX < SCROLL_STRIP_X) drawMenuScreen();
  } else if (currentScreen == SCREEN_MENU) {
    handleMenuTap(lastTouchX, lastTouchY);
  } else if (currentScreen == SCREEN_SETTINGS) {
    handleSettingsTap(lastTouchX, lastTouchY);
  } else if (currentScreen == SCREEN_TIME_EDITOR) {
    handleTimeEditorTap(lastTouchX, lastTouchY);
  } else if (currentScreen == SCREEN_CONFIRM_CALIBRATION) {
    handleCalibrationConfirmTap(lastTouchX, lastTouchY);
  } else if (currentScreen == SCREEN_ANALOG) {
    drawMenuScreen();
  } else if (currentScreen == SCREEN_AIR || currentScreen == SCREEN_DETAILS) {
    drawMenuScreen();
  } else if (currentScreen == SCREEN_CALENDAR) {
    // upper third = previous month, middle third = back, lower third = next month
    if (lastTouchY < tft.height() / 3) {
      calendarMonthOffset--;
      drawCalendarScreen();
    } else if (lastTouchY < tft.height() * 2 / 3) {
      drawMenuScreen();
    } else {
      calendarMonthOffset++;
      drawCalendarScreen();
    }
  } else if (lastUpdateMillis != 0 && (lastTouchY < ZONE_WEATHER_END_Y || lastTouchY >= ZONE_FORECAST_END_Y)) {
    // everywhere but the 4 day forecast
    drawMenuScreen();
  } else if (lastUpdateMillis == 0 || now - lastUpdateMillis >= TOUCH_REFRESH_COOLDOWN_MS) {
    log_i("Touch tap, refreshing the weather.");
    lastUpdateMillis = 0;
  }
}

// Shown before the XPT2046 calibration. Holding BOOT skips it (touch screen unused until the next restart), e.g. if no
// such touch screen is connected.
bool confirmTouchCalibration() {
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString("Touch calibration", centerWidth, 100);
  ofr.setFontSize(18);
  ofr.cdrawString("Touch the marked corners", centerWidth, 160);
  ofr.cdrawString("No touch screen?", centerWidth, 230);
  ofr.cdrawString("Hold BOOT now", centerWidth, 260);
  unsigned long start = millis();
  while (millis() - start < 5000) {
    if (digitalRead(CONFIG_BUTTON_PIN) == LOW) return false;
    delay(20);
  }
  return true;
}

void drawConfigPortalInfo(const char *apName, const char *apPassword) {
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString("Settings", centerWidth, 40);
  ofr.setFontSize(18);
  ofr.cdrawString("1. Connect to WiFi:", centerWidth, 100);
  ofr.setFontSize(24);
  ofr.cdrawString(apName, centerWidth, 130);
  if (strlen(apPassword) > 0) {
    ofr.setFontSize(18);
    ofr.cdrawString("password:", centerWidth, 175);
    ofr.setFontSize(24);
    ofr.cdrawString(apPassword, centerWidth, 200);
  }
  ofr.setFontSize(18);
  ofr.cdrawString("2. Open in browser:", centerWidth, 270);
  ofr.setFontSize(24);
  ofr.cdrawString("192.168.4.1", centerWidth, 300);
}

void drawAstro() {
  time_t tnow = time(nullptr);
  struct tm *nowUtc = gmtime(&tnow);

  SunMoonCalc smCalc = SunMoonCalc(mkgmtime(nowUtc), currentWeather.lat, currentWeather.lon);
  const SunMoonCalc::Result result = smCalc.calculateSunAndMoonData();

  ofr.setFontSize(20);
  ofr.cdrawString(SUN_MOON_LABEL[0].c_str(), 60, 365);
  ofr.cdrawString(SUN_MOON_LABEL[1].c_str(), tft.width() - 60, 365);
  refreshClock();

  ofr.setFontSize(18);
  // Sun
  strftime(timestampBuffer, 26, UI_TIME_FORMAT_NO_SECONDS, localtime(&result.sun.rise));
  ofr.cdrawString(timestampBuffer, 60, 400);
  strftime(timestampBuffer, 26, UI_TIME_FORMAT_NO_SECONDS, localtime(&result.sun.set));
  ofr.cdrawString(timestampBuffer, 60, 425);

  // Moon
  strftime(timestampBuffer, 26, UI_TIME_FORMAT_NO_SECONDS, localtime(&result.moon.rise));
  ofr.cdrawString(timestampBuffer, tft.width() - 60, 400);
  strftime(timestampBuffer, 26, UI_TIME_FORMAT_NO_SECONDS, localtime(&result.moon.set));
  ofr.cdrawString(timestampBuffer, tft.width() - 60, 425);
  refreshClock();

  // Moon icon
  int imageIndex = round(result.moon.age * NUMBER_OF_MOON_IMAGES / LUNAR_MONTH);
  if (imageIndex == NUMBER_OF_MOON_IMAGES) imageIndex = NUMBER_OF_MOON_IMAGES - 1;
  ui.drawBmp("/moon/m-phase-" + String(imageIndex) + ".bmp", centerWidth - 37, 365);
  refreshClock();

  ofr.setFontSize(14);
  ofr.cdrawString(MOON_PHASES[result.moon.phase.index].c_str(), centerWidth, 455);

  log_i("Moon phase: %s, illumination: %f, age: %f -> image index: %d",
        result.moon.phase.name.c_str(), result.moon.illumination, result.moon.age, imageIndex);
}

void drawCurrentWeather() {
  // re-use variable throughout function
  String text = "";

  // icon
  String weatherIcon = getWeatherIconName(currentWeather.weatherId, true);
  ui.drawBmp("/weather/" + weatherIcon + ".bmp", 5, 125);
  refreshClock();
  // tft.drawRect(5, 125, 100, 100, 0x4228);

  // shrink the font until the description fits the screen width
  const char *weatherDescriptionText = currentWeather.description.c_str();
#ifdef WEATHER_DESCRIPTION_TEST_TEXT
  weatherDescriptionText = WEATHER_DESCRIPTION_TEST_TEXT;
#endif
  uint8_t descriptionFontSize = 24;
  ofr.setFontSize(descriptionFontSize);
  while (descriptionFontSize > 14 && ofr.getTextWidth("%s", weatherDescriptionText) > tft.width() - 10) {
    descriptionFontSize -= 2;
    ofr.setFontSize(descriptionFontSize);
  }
  uint16_t descriptionColor = TFT_YELLOW;
  String staleText;
  if (weatherDataStale()) {
    // the requests keep failing: say how old the data is instead of the description
    struct tm updated, today;
    time_t nowTime = time(nullptr);
    localtime_r(&lastSuccessTime, &updated);
    localtime_r(&nowTime, &today);
    char when[24];
    strftime(when, sizeof(when), UI_TIME_FORMAT_NO_SECONDS, &updated);
    staleText = DATA_FROM + " ";
    if (updated.tm_yday != today.tm_yday || updated.tm_year != today.tm_year) {
      char day[8];
      snprintf(day, sizeof(day), "%02d.%02d ", updated.tm_mday, updated.tm_mon + 1);
      staleText += day;
    }
    staleText += when;
    weatherDescriptionText = staleText.c_str();
    descriptionColor = tft.color565(255, 140, 0);
    ofr.setFontSize(descriptionFontSize);
  }
  ofr.cdrawString(weatherDescriptionText, centerWidth, 95, descriptionColor, TFT_BLACK);
  refreshClock();

  // temperature incl. symbol, slightly shifted to the right to find better balance due to the ° symbol
  ofr.setFontSize(48);
  text = String(currentWeather.temp, 1) + "°";
  ofr.cdrawString(text.c_str(), centerWidth + 10, 124);
  refreshClock();

  ofr.setFontSize(18);
  // humidity
  text = String(currentWeather.humidity) + " %";
  ofr.cdrawString(text.c_str(), centerWidth, 178, TFT_CYAN, TFT_BLACK);

  // pressure
  // cdrawString ignores setFontColor(), so the color is passed explicitly
  text = String(currentWeather.pressure) + " hPa";
  ofr.cdrawString(text.c_str(), centerWidth, 200, TFT_GREEN, TFT_BLACK);
  
  // wind rose icon
  int windAngleIndex = round(currentWeather.windDeg * 8 / 360);
  if (windAngleIndex > 7) windAngleIndex = 0;
  ui.drawBmp("/wind/" + WIND_ICON_NAMES[windAngleIndex] + ".bmp", tft.width() - 80, 125);
  refreshClock();
  // tft.drawRect(tft.width() - 80, 125, 75, 75, 0x4228);

  // wind speed
  text = String(currentWeather.windSpeed, 0);
  if (IS_METRIC) text += " m/s";
  else text += " mph";
  // the clock changed the font size
  ofr.setFontSize(18);
  ofr.cdrawString(text.c_str(), tft.width() - 43, 200);
}

void drawForecast() {
  DayForecast* dayForecasts = calculateDayForecasts(forecasts);
  for (int i = 0; i < NUMBER_OF_DAY_FORECASTS; i++) {
    log_i("[%d] condition code: %d, hour: %d, temp: %.1f/%.1f", dayForecasts[i].day,
          dayForecasts[i].conditionCode, dayForecasts[i].conditionHour, dayForecasts[i].minTemp,
          dayForecasts[i].maxTemp);
  }

  int widthEigth = tft.width() / 8;
  for (int i = 0; i < NUMBER_OF_DAY_FORECASTS; i++) {
    int x = widthEigth * ((i * 2) + 1);
    ofr.setFontSize(24);
    ofr.cdrawString(WEEKDAYS_ABBR[dayForecasts[i].day].c_str(), x, 235);
    ofr.setFontSize(18);
    ofr.cdrawString(String(String(dayForecasts[i].minTemp, 0) + "-" + String(dayForecasts[i].maxTemp, 0) + "°").c_str(), x, 265);
    ui.drawBmp("/weather-small/" + getWeatherIconName(dayForecasts[i].conditionCode, false) + ".bmp", x - 25, 295);
    refreshClock();
  }
}

void drawProgress(const char *text, int8_t percentage) {
  ofr.setFontSize(24);
  int pbWidth = tft.width() - 100;
  int pbX = (tft.width() - pbWidth)/2;
  int pbY = 260;
  int progressTextY = 210;

  tft.fillRect(0, progressTextY, tft.width(), 40, TFT_BLACK);
  ofr.cdrawString(text, centerWidth, progressTextY);
  ui.drawProgressBar(pbX, pbY, pbWidth, 15, percentage, TFT_WHITE, TFT_TP_BLUE);
}

void drawSeparator(uint16_t y) {
  tft.drawFastHLine(10, y, tft.width() - 2 * 15, 0x4228);
}

// Line chart inside a frame starting at y = top. The values are placed on the X axis by their time (UTC seconds) between
// xStart and xEnd; the Y axis scale is chosen automatically. Samples further apart than maxGapSeconds (0 = never)
// are not connected. The X axis shows the weekday of each local day.
void drawLineChart(int16_t top, const char *title, const uint32_t *times, const float *values, uint16_t count,
                   uint32_t xStart, uint32_t xEnd, uint32_t maxGapSeconds, uint16_t color) {
  const int16_t plotX = 50 + CHART_OFFSET_X;
  const int16_t plotW = tft.width() - 50 - 10;
  const int16_t plotY = top + 28;
  const int16_t plotH = 140;
  const uint16_t gridColor = 0x4228;

  ofr.setFontSize(16);
  ofr.cdrawString(title, plotX + plotW / 2, top, TFT_WHITE, TFT_BLACK);

  if (count == 0) {
    tft.drawRect(plotX, plotY, plotW + 1, plotH + 1, TFT_DARKGREY);
    ofr.setFontSize(16);
    ofr.cdrawString(CHART_NO_DATA.c_str(), plotX + plotW / 2, plotY + plotH / 2 - 10, TFT_LIGHTGREY, TFT_BLACK);
    return;
  }

  float minValue = values[0];
  float maxValue = values[0];
  for (uint16_t i = 1; i < count; i++) {
    minValue = min(minValue, values[i]);
    maxValue = max(maxValue, values[i]);
  }
  // smallest grid step that needs at most 5 intervals, and at least 3 intervals so that flat data doesn't look odd
  const float steps[] = {1, 2, 5, 10, 20, 50, 100};
  float step = steps[6];
  for (float s : steps) {
    if (ceilf(maxValue / s) - floorf(minValue / s) <= 5) {
      step = s;
      break;
    }
  }
  float axisMin = floorf(minValue / step) * step;
  float axisMax = ceilf(maxValue / step) * step;
  while (axisMax - axisMin < 3 * step) {
    axisMax += step;
    if (axisMax - axisMin < 3 * step) axisMin -= step;
  }
  float axisRange = axisMax - axisMin;

  // Y axis: dotted grid lines with labels
  ofr.setFontSize(14);
  for (float v = axisMin; v <= axisMax + 0.001f; v += step) {
    int16_t y = plotY + plotH - (int16_t)roundf((v - axisMin) / axisRange * plotH);
    for (int16_t x = plotX; x < plotX + plotW; x += 4) tft.drawFastHLine(x, y, 2, gridColor);
    ofr.rdrawString(String(v, 0).c_str(), plotX - 5, y - 8, TFT_WHITE, TFT_BLACK);
  }
  tft.drawFastVLine(plotX, plotY, plotH + 1, TFT_DARKGREY);
  tft.drawFastHLine(plotX, plotY + plotH, plotW + 1, TFT_DARKGREY);

  // X axis: one weekday label per local day; a dotted line marks the start of each following day
  auto timeX = [&](uint32_t t) {
    return (int16_t)(plotX + (int64_t)((int32_t)(t - xStart)) * plotW / (int32_t)(xEnd - xStart));
  };
  time_t windowStart = xStart;
  struct tm day;
  localtime_r(&windowStart, &day);
  day.tm_hour = 0;
  day.tm_min = 0;
  day.tm_sec = 0;
  day.tm_isdst = -1;
  time_t dayStart = mktime(&day);
  while (dayStart < (time_t)xEnd) {
    struct tm nextDay = day;
    nextDay.tm_mday++;
    nextDay.tm_isdst = -1;
    time_t dayEnd = mktime(&nextDay);

    int16_t fromX = timeX(max((uint32_t)dayStart, xStart));
    int16_t toX = timeX(min((uint32_t)dayEnd, xEnd));
    if ((uint32_t)dayStart > xStart) {
      for (int16_t y = plotY; y < plotY + plotH; y += 4) tft.drawFastVLine(fromX, y, 2, gridColor);
    }
    // skip the label of a day shown only partly, it wouldn't fit
    if (toX - fromX >= 36) {
      ofr.cdrawString(WEEKDAYS_ABBR[day.tm_wday].c_str(), (fromX + toX) / 2, plotY + plotH + 6, TFT_LIGHTGREY, TFT_BLACK);
    }
    day = nextDay;
    dayStart = dayEnd;
  }

  // data, drawn 2 px thick; a sample without a neighbour to connect to is drawn as a dot
  auto connected = [&](uint16_t a, uint16_t b) { return maxGapSeconds == 0 || times[b] - times[a] <= maxGapSeconds; };
  int16_t lastX = 0;
  int16_t lastY = 0;
  for (uint16_t i = 0; i < count; i++) {
    int16_t x = timeX(times[i]);
    int16_t y = plotY + plotH - (int16_t)roundf((values[i] - axisMin) / axisRange * plotH);
    bool linkPrev = i > 0 && connected(i - 1, i);
    bool linkNext = i + 1 < count && connected(i, i + 1);
    if (linkPrev) {
      tft.drawLine(lastX, lastY, x, y, color);
      tft.drawLine(lastX, lastY + 1, x, y + 1, color);
    } else if (!linkNext) {
      tft.fillCircle(x, y, 1, color);
    }
    lastX = x;
    lastY = y;
  }
}

// Samples shared by both chart screens; static so that they don't use the stack
static uint32_t chartTimes[HISTORY_MAX_SAMPLES];
static float chartTemperatures[HISTORY_MAX_SAMPLES];
static float chartPressures[HISTORY_MAX_SAMPLES];

void drawChartScreen(const String &title, const String &hint, uint16_t count, uint32_t xStart, uint32_t xEnd,
                     uint32_t maxGapSeconds) {
  tft.fillScreen(TFT_BLACK);

  ofr.setFontSize(24);
  ofr.cdrawString(title.c_str(), centerWidth + CHART_OFFSET_X, 8, TFT_YELLOW, TFT_BLACK);

  String temperatureTitle = CHART_TEMPERATURE + (IS_METRIC ? " (°C)" : " (°F)");
  String pressureTitle = CHART_PRESSURE + " (hPa)";
  drawLineChart(45, temperatureTitle.c_str(), chartTimes, chartTemperatures, count, xStart, xEnd, maxGapSeconds,
                TFT_ORANGE);
  drawLineChart(250, pressureTitle.c_str(), chartTimes, chartPressures, count, xStart, xEnd, maxGapSeconds,
                TFT_GREEN);

  ofr.setFontSize(14);
  ofr.cdrawString(hint.c_str(), centerWidth + CHART_OFFSET_X, 458, TFT_DARKGREY, TFT_BLACK);
}

void drawForecastScreen() {
  currentScreen = SCREEN_FORECAST;
  for (uint16_t i = 0; i < CHART_FORECAST_POINTS; i++) {
    chartTimes[i] = forecasts[i].observationTime;
    chartTemperatures[i] = forecasts[i].temp;
    chartPressures[i] = forecasts[i].pressure;
  }
  drawChartScreen(CHART_TITLE, CHART_HINT_FORECAST, CHART_FORECAST_POINTS, chartTimes[0],
                  chartTimes[CHART_FORECAST_POINTS - 1], 0);
}

void drawHistoryScreen() {
  currentScreen = SCREEN_HISTORY;
  uint32_t now = time(nullptr);
  uint32_t windowStart = now - HISTORY_DAYS * 86400UL;
  uint16_t count = 0;
  for (uint16_t i = 0; i < historyCount; i++) {
    if (history[i].time < windowStart || history[i].time > now) continue;
    chartTimes[count] = history[i].time;
    float celsius = history[i].temperature / 10.0f;
    chartTemperatures[count] = IS_METRIC ? celsius : celsius * 1.8f + 32;
    chartPressures[count] = history[i].pressure;
    count++;
  }
  drawChartScreen(CHART_HISTORY_TITLE, CHART_HINT_HISTORY, count, windowStart, now, HISTORY_MAX_GAP_SECONDS);
}

void drawCalendarScreen() {
  currentScreen = SCREEN_CALENDAR;
  tft.fillScreen(TFT_BLACK);

  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) {
    ofr.setFontSize(16);
    ofr.cdrawString(CHART_NO_DATA.c_str(), centerWidth, 220, TFT_LIGHTGREY, TFT_BLACK);
    return;
  }
  struct tm today;
  localtime_r(&now, &today);

  int totalMonths = max(0, today.tm_year * 12 + today.tm_mon + calendarMonthOffset);
  int year = 1900 + totalMonths / 12;
  int month = totalMonths % 12;
  struct tm firstDay = {};
  firstDay.tm_year = year - 1900;
  firstDay.tm_mon = month;
  firstDay.tm_mday = 1;
  firstDay.tm_hour = 12;
  firstDay.tm_isdst = -1;
  mktime(&firstDay);
  const uint8_t monthLengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
  int daysInMonth = monthLengths[month] + (month == 1 && leapYear ? 1 : 0);
  // the week starts on Monday
  int firstColumn = (firstDay.tm_wday + 6) % 7;

  ofr.setFontSize(24);
  String title = MONTHS[month] + " " + String(year);
  ofr.cdrawString(title.c_str(), centerWidth, 15, TFT_YELLOW, TFT_BLACK);

  const int16_t cellWidth = tft.width() / 7;
  const int16_t gridX = (tft.width() - 7 * cellWidth) / 2;
  const int16_t headerY = 70;
  const int16_t firstRowY = 103;
  const int16_t rowHeight = 46;
  auto columnColor = [](int column, uint16_t weekdayColor) {
    return column == 5 ? COLOR_SATURDAY : column == 6 ? COLOR_SUNDAY : weekdayColor;
  };

  ofr.setFontSize(16);
  for (int column = 0; column < 7; column++) {
    int16_t centerX = gridX + column * cellWidth + cellWidth / 2;
    ofr.cdrawString(WEEKDAYS_ABBR[(column + 1) % 7].c_str(), centerX, headerY, columnColor(column, TFT_LIGHTGREY),
                    TFT_BLACK);
  }

  ofr.setFontSize(20);
  for (int day = 1; day <= daysInMonth; day++) {
    int cell = firstColumn + day - 1;
    int column = cell % 7;
    int16_t centerX = gridX + column * cellWidth + cellWidth / 2;
    int16_t rowY = firstRowY + (cell / 7) * rowHeight;
    bool isToday = calendarMonthOffset == 0 && day == today.tm_mday;
    uint16_t background = TFT_BLACK;
    uint16_t color = columnColor(column, TFT_WHITE);
#ifdef LANGUAGE_PL
    // public holidays are red like Sundays
    if (polishHolidayName(year, month + 1, day) != nullptr) color = COLOR_SUNDAY;
#endif
    if (isToday) {
      background = TFT_GREEN;
      color = TFT_BLACK;
      tft.fillRoundRect(centerX - 19, rowY, 38, 38, 6, background);
    }
    ofr.cdrawString(String(day).c_str(), centerX, rowY + 8, color, background);
  }

#ifdef LANGUAGE_PL
  // name days of today and the holiday, below the grid (only for the current month)
  if (calendarMonthOffset == 0) {
    // "Imieniny:" in cyan, the names in white, the rest of them on a second line; the font shrinks until the lines fit
    String label = String(nameday_label);
    String firstNames, secondNames;
    namedayLines(today.tm_mon + 1, today.tm_mday, firstNames, secondNames);
    const int32_t gap = 6;
    uint8_t nameFontSize = 20;
    ofr.setFontSize(nameFontSize);
    while (nameFontSize > 14 &&
           (ofr.getTextWidth("%s", label.c_str()) + gap + ofr.getTextWidth("%s", firstNames.c_str()) >
                tft.width() - 10 ||
            ofr.getTextWidth("%s", secondNames.c_str()) > tft.width() - 10)) {
      nameFontSize -= 2;
      ofr.setFontSize(nameFontSize);
    }
    int32_t labelWidth = ofr.getTextWidth("%s", label.c_str());
    int32_t nameX = centerWidth - (labelWidth + gap + ofr.getTextWidth("%s", firstNames.c_str())) / 2;
    ofr.drawString(label.c_str(), nameX, 378, TFT_CYAN, TFT_BLACK);
    ofr.drawString(firstNames.c_str(), nameX + labelWidth + gap, 378, TFT_WHITE, TFT_BLACK);
    if (secondNames.length() > 0) ofr.cdrawString(secondNames.c_str(), centerWidth, 404, TFT_WHITE, TFT_BLACK);
    ofr.setFontSize(16);
    const char *holiday = polishHolidayName(1900 + today.tm_year, today.tm_mon + 1, today.tm_mday);
    if (holiday != nullptr) ofr.cdrawString(holiday, centerWidth, 432, COLOR_SUNDAY, TFT_BLACK);
  }
#endif

  ofr.setFontSize(14);
  ofr.cdrawString(CALENDAR_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
}

void drawAboutScreen() {
  currentScreen = SCREEN_ABOUT;
  tft.fillScreen(TFT_BLACK);

  ofr.setFontSize(24);
  ofr.cdrawString(ABOUT_TITLE.c_str(), centerWidth, 8, TFT_YELLOW, TFT_BLACK);
  ofr.setFontSize(16);
  String name = String(APP_NAME) + " v" + VERSION;
  ofr.cdrawString(name.c_str(), centerWidth, 42, TFT_WHITE, TFT_BLACK);
  String author = ABOUT_AUTHOR + ": " + AUTHOR_NAME;
  ofr.cdrawString(author.c_str(), centerWidth, 64, TFT_WHITE, TFT_BLACK);
  ofr.setFontSize(14);
  ofr.cdrawString(ABOUT_BASED_ON.c_str(), centerWidth, 86, TFT_LIGHTGREY, TFT_BLACK);

  // QR code of the project URL: black modules on a white square including the quiet zone
  const uint8_t qrVersion = 4;
  const int16_t moduleSize = 6;
  const int16_t quietZone = 4;
  QRCode qrcode;
  uint8_t qrData[qrcode_getBufferSize(qrVersion)];
  qrcode_initText(&qrcode, qrData, qrVersion, ECC_MEDIUM, PROJECT_URL);
  int16_t qrSize = (qrcode.size + 2 * quietZone) * moduleSize;
  int16_t qrX = (tft.width() - qrSize) / 2;
  int16_t qrY = 112;
  tft.fillRect(qrX, qrY, qrSize, qrSize, TFT_WHITE);
  for (uint8_t y = 0; y < qrcode.size; y++) {
    for (uint8_t x = 0; x < qrcode.size; x++) {
      if (qrcode_getModule(&qrcode, x, y)) {
        tft.fillRect(qrX + (x + quietZone) * moduleSize, qrY + (y + quietZone) * moduleSize, moduleSize, moduleSize,
                     TFT_BLACK);
      }
    }
  }

  // device info
  String line = "IP " + WiFi.localIP().toString() + "   WiFi " + String(WiFi.RSSI()) + " dBm";
  ofr.cdrawString(line.c_str(), centerWidth, 372, TFT_WHITE, TFT_BLACK);
  time_t updated = lastSuccessTime;
  strftime(timestampBuffer, sizeof(timestampBuffer), UI_TIME_FORMAT_NO_SECONDS, localtime(&updated));
  line = ABOUT_LAST_UPDATE + ": " + timestampBuffer;
  ofr.cdrawString(line.c_str(), centerWidth, 392, TFT_WHITE, TFT_BLACK);
  uint32_t uptime = millis() / 1000;
  char uptimeText[24];
  snprintf(uptimeText, sizeof(uptimeText), "%ud %02u:%02u", (unsigned)(uptime / 86400),
           (unsigned)(uptime % 86400 / 3600), (unsigned)(uptime % 3600 / 60));
  line = ABOUT_UPTIME + ": " + uptimeText;
  ofr.cdrawString(line.c_str(), centerWidth, 412, TFT_WHITE, TFT_BLACK);
  line = ABOUT_NEXT_UPDATE + ": " + nextUpdateText();
  ofr.cdrawString(line.c_str(), centerWidth, 432, TFT_WHITE, TFT_BLACK);

  ofr.cdrawString(ABOUT_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
}

// ---- air quality screen ------------------------------------------------------------------------------------------

uint16_t airLevelColor(uint8_t level) {
  switch (level) {
    case 0: return tft.color565(0, 200, 60);
    case 1: return tft.color565(150, 220, 0);
    case 2: return tft.color565(255, 220, 0);
    case 3: return tft.color565(255, 140, 0);
    case 4: return tft.color565(255, 50, 40);
    default: return tft.color565(190, 0, 120);
  }
}

// A bar with a coloured segment for each level and a white marker at the value
void drawAirBar(int16_t y, float value, const float *limits) {
  const int16_t barX = 10;
  const int16_t barWidth = 300;
  float maxValue = limits[AIR_LEVEL_COUNT - 2] * 1.25f;
  int16_t segmentStart = barX;
  for (uint8_t level = 0; level < AIR_LEVEL_COUNT; level++) {
    float upper = level < AIR_LEVEL_COUNT - 1 ? limits[level] : maxValue;
    int16_t segmentEnd = barX + lroundf(barWidth * upper / maxValue);
    tft.fillRect(segmentStart, y, segmentEnd - segmentStart, 8, airLevelColor(level));
    segmentStart = segmentEnd;
  }
  int16_t markerX = barX + lroundf(barWidth * min(value, maxValue) / maxValue);
  tft.fillRect(markerX - 2, y - 4, 4, 16, TFT_WHITE);
}

// A pollutant: name and value (in the colour of its level) above its bar
void drawAirRow(int16_t y, const char *name, float value, const float *limits) {
  char text[24];
  ofr.setFontSize(16);
  ofr.drawString(name, 10, y, TFT_WHITE, TFT_BLACK);
  snprintf(text, sizeof(text), "%.0f µg/m³", value);
  ofr.rdrawString(text, 310, y, airLevelColor(airLevel(value, limits)), TFT_BLACK);
  drawAirBar(y + 26, value, limits);
}

void drawAirScreen() {
  currentScreen = SCREEN_AIR;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(AIR_TITLE.c_str(), centerWidth, 8, TFT_YELLOW, TFT_BLACK);
  ofr.setFontSize(14);
  ofr.cdrawString(ABOUT_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
  if (!airQuality.valid) {
    ofr.setFontSize(20);
    ofr.cdrawString(AIR_NO_DATA.c_str(), centerWidth, 200, TFT_LIGHTGREY, TFT_BLACK);
    return;
  }

  uint8_t level = airOverallLevel(airQuality);
  uint16_t color = airLevelColor(level);
  tft.fillRoundRect(10, 44, 300, 52, 10, color);
  ofr.setFontSize(28);
  ofr.cdrawString(AIR_LEVEL_NAMES[level].c_str(), centerWidth, 54, level >= 4 ? TFT_WHITE : TFT_BLACK, color);

  const int16_t rowPitch = 44;
  int16_t y = 110;
  drawAirRow(y, "PM2.5", airQuality.pm25, AIR_PM25_LIMITS);
  drawAirRow(y += rowPitch, "PM10", airQuality.pm10, AIR_PM10_LIMITS);
  drawAirRow(y += rowPitch, "NO2", airQuality.no2, AIR_NO2_LIMITS);
  drawAirRow(y += rowPitch, "O3", airQuality.o3, AIR_O3_LIMITS);
  drawAirRow(y += rowPitch, "SO2", airQuality.so2, AIR_SO2_LIMITS);

  // advice: ventilating and a walk
  tft.drawFastHLine(10, 338, 300, 0x4228);
  const uint16_t green = airLevelColor(0), yellow = airLevelColor(2), red = airLevelColor(4);
  const String &ventilation = level <= 1 ? AIR_YES : level == 2 ? AIR_SHORT : AIR_NO;
  uint16_t ventilationColor = level <= 1 ? green : level == 2 ? yellow : red;
  const String &walk = level <= 2 ? AIR_YES : level == 3 ? AIR_SHORT : AIR_LIMIT;
  uint16_t walkColor = level <= 2 ? green : level == 3 ? yellow : red;
  ofr.setFontSize(20);
  ofr.drawString(AIR_VENTILATION.c_str(), 10, 350, TFT_WHITE, TFT_BLACK);
  ofr.rdrawString(ventilation.c_str(), 310, 350, ventilationColor, TFT_BLACK);
  ofr.drawString(AIR_WALK.c_str(), 10, 382, TFT_WHITE, TFT_BLACK);
  ofr.rdrawString(walk.c_str(), 310, 382, walkColor, TFT_BLACK);

  char text[48];
  ofr.setFontSize(12);
  snprintf(text, sizeof(text), "AQI OpenWeatherMap: %d / 5", airQuality.aqi);
  ofr.cdrawString(text, centerWidth, 414, TFT_LIGHTGREY, TFT_BLACK);
  ofr.cdrawString(AIR_SOURCE.c_str(), centerWidth, 432, TFT_DARKGREY, TFT_BLACK);
}

// ---- details and astronomy screen --------------------------------------------------------------------------------

// Length of the day in seconds from the sun rise and set of a calculation, -1 if the sun does not rise or set
long sunDaySeconds(const SunMoonCalc::Result &result) {
  if (result.sun.rise <= 0 || result.sun.set <= 0) return -1;
  long seconds = (long)(result.sun.set - result.sun.rise);
  if (seconds < 0) seconds += 86400;
  return seconds;
}

// Noon (UTC) of the last 21st of June or December that is not in the future
time_t lastSolstice(bool december, time_t now) {
  struct tm local;
  localtime_r(&now, &local);
  struct tm solstice = {};
  solstice.tm_year = local.tm_year;
  solstice.tm_mon = december ? 11 : 5;
  solstice.tm_mday = 21;
  solstice.tm_hour = 12;
  time_t t = mkgmtime(&solstice);
  if (t > now) {
    solstice.tm_year--;
    t = mkgmtime(&solstice);
  }
  return t;
}

// Noon of the local calendar day (optionally shifted by whole days), returned as UTC timestamp.
time_t localNoonTimestamp(time_t now, int dayOffset = 0) {
  struct tm local;
  localtime_r(&now, &local);
  local.tm_mday += dayOffset;
  local.tm_hour = 12;
  local.tm_min = 0;
  local.tm_sec = 0;
  return mktime(&local);
}

// Change of the pressure in the last 3 hours from the stored history, false if there is no sample around that time
bool pressureChange3h(int &change) {
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now) || currentWeather.pressure == 0) return false;
  long target = (long)now - 3 * 3600;
  long bestDistance = 75 * 60;
  int found = -1;
  for (uint16_t i = 0; i < historyCount; i++) {
    long distance = labs((long)history[i].time - target);
    if (distance < bestDistance) {
      bestDistance = distance;
      found = i;
    }
  }
  if (found < 0) return false;
  change = (int)currentWeather.pressure - (int)history[found].pressure;
  return true;
}

// Dew point (Magnus formula) in the displayed unit, false without a humidity
bool dewPoint(float &result) {
  if (currentWeather.humidity == 0) return false;
  float celsius = IS_METRIC ? currentWeather.temp : (currentWeather.temp - 32) / 1.8f;
  const float a = 17.62f, b = 243.12f;
  float gamma = a * celsius / (b + celsius) + logf(currentWeather.humidity / 100.0f);
  float dew = b * gamma / (a - gamma);
  result = IS_METRIC ? dew : dew * 1.8f + 32;
  return true;
}

String daysText(double days) {
  long n = lround(days);
  if (n <= 0) return DETAILS_TODAY;
  return DETAILS_IN + String(n) + (n == 1 ? DETAILS_DAY : DETAILS_DAYS);
}

// Texts of the summary: at most two phrases, the first with a capital letter, the second continues the sentence
String detailsSummary() {
  const float toMetersPerSecond = IS_METRIC ? 1.0f : 0.44704f;
  float wind = currentWeather.windSpeed * toMetersPerSecond;
  float gust = currentWeather.windGust * toMetersPerSecond;
  float feelsDifference = (currentWeather.feelsLike - currentWeather.temp) * (IS_METRIC ? 1.0f : 5.0f / 9.0f);
  int pressureChange = 0;
  bool hasPressureChange = pressureChange3h(pressureChange);
  float celsius = IS_METRIC ? currentWeather.temp : (currentWeather.temp - 32) / 1.8f;

  const String *phrases[2];
  uint8_t count = 0;
  auto add = [&](const String &phrase) {
    if (count < 2) phrases[count++] = &phrase;
  };
  if (gust >= 14) add(SUMMARY_GUSTS);
  else if (wind >= 10) add(SUMMARY_WIND);
  if (feelsDifference <= -4) add(SUMMARY_COLDER);
  else if (feelsDifference >= 4) add(SUMMARY_WARMER);
  if (currentWeather.visibility > 0 && currentWeather.visibility < 1000) add(SUMMARY_LOW_VISIBILITY);
  if (hasPressureChange && pressureChange <= -4) add(SUMMARY_PRESSURE_DROP);
  else if (hasPressureChange && pressureChange >= 4) add(SUMMARY_PRESSURE_RISE);
  if (celsius <= 0) add(SUMMARY_FROST);
  if (count == 0) return SUMMARY_CALM;

  String text = *phrases[0];
  if (count == 2) {
    String second = *phrases[1];
    // the second phrase continues the sentence
    if (second.length() > 0 && second[0] >= 'A' && second[0] <= 'Z') second.setCharAt(0, second[0] + ('a' - 'A'));
    text += ", " + second;
  }
  return text;
}

// Centered text broken into lines at spaces
void drawWrappedText(const String &text, int16_t y, int16_t maxWidth, int16_t lineHeight, uint16_t color) {
  String line;
  int start = 0;
  while (start <= (int)text.length()) {
    int end = text.indexOf(' ', start);
    if (end < 0) end = text.length();
    String word = text.substring(start, end);
    String candidate = line.length() == 0 ? word : line + " " + word;
    if (line.length() > 0 && ofr.getTextWidth("%s", candidate.c_str()) > maxWidth) {
      ofr.cdrawString(line.c_str(), centerWidth, y, color, TFT_BLACK);
      y += lineHeight;
      line = word;
    } else {
      line = candidate;
    }
    start = end + 1;
  }
  if (line.length() > 0) ofr.cdrawString(line.c_str(), centerWidth, y, color, TFT_BLACK);
}

void drawDetailsRow(int16_t &y, const String &label, const String &value) {
  ofr.setFontSize(16);
  ofr.drawString(label.c_str(), 10, y, TFT_WHITE, TFT_BLACK);
  ofr.rdrawString(value.c_str(), 310, y, TFT_CYAN, TFT_BLACK);
  y += 22;
}

void drawDetailsHeading(int16_t &y, const String &text) {
  ofr.setFontSize(16);
  ofr.drawString(text.c_str(), 10, y, TFT_YELLOW, TFT_BLACK);
  tft.drawFastHLine(10, y + 22, tft.width() - 20, 0x4228);
  y += 26;
}

void drawDetailsScreen() {
  unsigned long drawStart = millis();
  currentScreen = SCREEN_DETAILS;
  tft.fillScreen(TFT_BLACK);

  // title (shrinks to fit) and the place
  int titleSize = 24;
  ofr.setFontSize(titleSize);
  while (titleSize > 16 && ofr.getTextWidth("%s", DETAILS_TITLE.c_str()) > tft.width() - 10) {
    titleSize -= 2;
    ofr.setFontSize(titleSize);
  }
  ofr.cdrawString(DETAILS_TITLE.c_str(), centerWidth, 6, TFT_YELLOW, TFT_BLACK);
  ofr.setFontSize(14);
  String place = currentWeather.cityName;
  if (currentWeather.country.length() > 0) place += ", " + currentWeather.country;
  ofr.cdrawString(place.c_str(), centerWidth, 34, TFT_LIGHTGREY, TFT_BLACK);
  ofr.setFontSize(14);
  ofr.cdrawString(ABOUT_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);

  char text[48];
  int16_t y = 56;
  drawDetailsHeading(y, DETAILS_WEATHER);

  snprintf(text, sizeof(text), "%.0f°", currentWeather.feelsLike);
  drawDetailsRow(y, DETAILS_FEELS, text);

  const char *windUnit = IS_METRIC ? "m/s" : "mph";
  if (currentWeather.windGust > 0) snprintf(text, sizeof(text), "%.0f (%.0f) %s", currentWeather.windSpeed, currentWeather.windGust, windUnit);
  else snprintf(text, sizeof(text), "%.0f %s", currentWeather.windSpeed, windUnit);
  drawDetailsRow(y, DETAILS_WIND, text);

  int pressureChange = 0;
  if (pressureChange3h(pressureChange)) snprintf(text, sizeof(text), "%d hPa (%+d / 3 h)", currentWeather.pressure, pressureChange);
  else snprintf(text, sizeof(text), "%d hPa", currentWeather.pressure);
  drawDetailsRow(y, DETAILS_PRESSURE, text);

  char visibility[16];
  if (!IS_METRIC) snprintf(visibility, sizeof(visibility), "%.1f mi", currentWeather.visibility * 0.000621371f);
  else if (currentWeather.visibility >= 1000) snprintf(visibility, sizeof(visibility), "%.0f km", currentWeather.visibility / 1000.0f);
  else snprintf(visibility, sizeof(visibility), "%d m", currentWeather.visibility);
  snprintf(text, sizeof(text), "%s / %d %%", visibility, currentWeather.clouds);
  drawDetailsRow(y, DETAILS_VISIBILITY_CLOUDS, text);

  float dew;
  if (dewPoint(dew)) snprintf(text, sizeof(text), "%.0f°", dew);
  else snprintf(text, sizeof(text), "--");
  drawDetailsRow(y, DETAILS_DEW_POINT, text);

  y += 6;
  drawDetailsHeading(y, DETAILS_SUN_MOON);

  time_t now = time(nullptr);
  double lat = currentWeather.lat, lon = currentWeather.lon;
  time_t todayNoon = localNoonTimestamp(now);
  SunMoonCalc::Result today = SunMoonCalc(todayNoon, lat, lon).calculateSunAndMoonData();
  long todaySeconds = sunDaySeconds(today);
  if (todaySeconds >= 0) {
    int minutes = (todaySeconds + 30) / 60;
    snprintf(text, sizeof(text), "%d h %02d min", minutes / 60, minutes % 60);
  } else {
    snprintf(text, sizeof(text), "--");
  }
  drawDetailsRow(y, DETAILS_DAY_LENGTH, text);

  time_t yesterdayNoon = localNoonTimestamp(now, -1);
  long yesterdaySeconds = sunDaySeconds(SunMoonCalc(yesterdayNoon, lat, lon).calculateSunAndMoonData());
  if (todaySeconds >= 0 && yesterdaySeconds >= 0) {
    long change = lround((todaySeconds - yesterdaySeconds) / 60.0);
    snprintf(text, sizeof(text), "%+ld min", change);
    drawDetailsRow(y, DETAILS_DAY_CHANGE, text);

    // since the shortest day while the days grow, since the longest one while they shrink
    bool growing = todaySeconds >= yesterdaySeconds;
    bool northern = lat >= 0;
    bool december = growing == northern;
    time_t solstice = lastSolstice(december, now);
    long solsticeSeconds = sunDaySeconds(SunMoonCalc(solstice, lat, lon).calculateSunAndMoonData());
    if (solsticeSeconds >= 0) {
      snprintf(text, sizeof(text), "%+ld min", lround((todaySeconds - solsticeSeconds) / 60.0));
      drawDetailsRow(y, growing ? DETAILS_SINCE_SHORTEST : DETAILS_SINCE_LONGEST, text);
    }
  }

  snprintf(text, sizeof(text), "%s, %.0f%%", MOON_PHASES[today.moon.phase.index].c_str(), today.moon.illumination * 100);
  drawDetailsRow(y, DETAILS_MOON, text);
  double age = today.moon.age;
  drawDetailsRow(y, DETAILS_FULL_MOON, daysText(fmod(LUNAR_MONTH * 1.5 - age, LUNAR_MONTH)));
  drawDetailsRow(y, DETAILS_NEW_MOON, daysText(fmod(LUNAR_MONTH * 2 - age, LUNAR_MONTH)));

  // summary in a sentence
  y += 8;
  tft.drawFastHLine(10, y, tft.width() - 20, 0x4228);
  ofr.setFontSize(16);
  drawWrappedText(detailsSummary(), y + 10, tft.width() - 20, 20, TFT_YELLOW);

  // when the data was updated and when the next update is due
  time_t updated = lastSuccessTime;
  strftime(timestampBuffer, sizeof(timestampBuffer), UI_TIME_FORMAT_NO_SECONDS, localtime(&updated));
  String updateLine = DETAILS_UPDATED + " " + timestampBuffer + ", " + DETAILS_NEXT + " " + nextUpdateText();
  ofr.setFontSize(14);
  ofr.cdrawString(updateLine.c_str(), centerWidth, 436, TFT_LIGHTGREY, TFT_BLACK);
  log_i("Details screen drawn in %lu ms", millis() - drawStart);
}

// ---- settings screen --------------------------------------------------------------------------------------------

enum SettingsRow { ROW_BRIGHTNESS, ROW_NIGHT_MODE, ROW_NIGHT_FROM, ROW_NIGHT_TO, ROW_CLOCK_MODE, ROW_CLOCK_FROM,
                   ROW_CLOCK_TO, ROW_UNITS, ROW_INTERVAL, ROW_CALIBRATION, ROW_WIFI };

const int16_t SETTINGS_ROW_TOP = 52;
const uint8_t SETTINGS_MAX_ROWS = 12;
// taps below this line go back (the "Back" button)
const int16_t SETTINGS_FOOTER_Y = 425;
const uint8_t SETTINGS_VISIBLE_ROWS = (SETTINGS_FOOTER_Y - SETTINGS_ROW_TOP) / SETTINGS_ROW_HEIGHT;
// the brightness bar: five segments, also a slider (touch and slide along it)
const int16_t BAR_SEGMENT_WIDTH = 32;
const int16_t BAR_SEGMENT_GAP = 4;
const int16_t BAR_WIDTH = 5 * BAR_SEGMENT_WIDTH + 4 * BAR_SEGMENT_GAP;
const int16_t BAR_X = SCROLL_CONTENT_RIGHT - BAR_WIDTH;

// the rows that are shown: the brightness ones need a backlight pin, the calibration only exists for resistive touch
uint8_t settingsRows(SettingsRow *rows) {
  uint8_t count = 0;
#ifdef TFT_BL
  rows[count++] = ROW_BRIGHTNESS;
  rows[count++] = ROW_NIGHT_MODE;
  if (appSettings.nightMode) {
    rows[count++] = ROW_NIGHT_FROM;
    rows[count++] = ROW_NIGHT_TO;
  }
#endif
  rows[count++] = ROW_CLOCK_MODE;
  if (appSettings.nightClock) {
    rows[count++] = ROW_CLOCK_FROM;
    rows[count++] = ROW_CLOCK_TO;
  }
  rows[count++] = ROW_UNITS;
  rows[count++] = ROW_INTERVAL;
  if (TOUCH_TYPE == TOUCH_XPT2046) rows[count++] = ROW_CALIBRATION;
  rows[count++] = ROW_WIFI;
  return count;
}

// the list scrolls only when more rows exist than fit on the screen
uint8_t settingsMaxScroll(uint8_t count) {
  return count > SETTINGS_VISIBLE_ROWS ? count - SETTINGS_VISIBLE_ROWS : 0;
}

// The scroll bar: a wide track along the right edge with a thumb at the position of the list
void drawScrollBar(int16_t top, int16_t height, int scroll, int maxScroll) {
  if (maxScroll <= 0) return;
  const int16_t barX = SCROLL_STRIP_X + 4;
  const int16_t barWidth = tft.width() - barX - 4;
  int16_t thumbHeight = max(36, height / (maxScroll + 1));
  int16_t thumbY = top + (height - thumbHeight) * scroll / maxScroll;
  tft.fillRoundRect(barX, top, barWidth, height, 6, 0x2104);
  tft.fillRoundRect(barX, thumbY, barWidth, thumbHeight, 6, TFT_LIGHTGREY);
}

// The list position for a finger at y on the scroll bar
int scrollFromTouch(uint16_t y, int16_t top, int16_t height, int maxScroll) {
  int position = constrain((int)y - top, 0, height - 1);
  return constrain(position * (maxScroll + 1) / height, 0, maxScroll);
}

// the brightness is always the first row (it only exists with a backlight pin)
void drawBrightnessBar() {
  for (int segment = 0; segment < 5; segment++) {
    uint16_t color = segment < appSettings.brightness ? TFT_CYAN : 0x39E7;
    tft.fillRoundRect(BAR_X + segment * (BAR_SEGMENT_WIDTH + BAR_SEGMENT_GAP), SETTINGS_ROW_TOP + 6,
                      BAR_SEGMENT_WIDTH, 34, 4, color);
  }
}

void drawSettingsScreen() {
  currentScreen = SCREEN_SETTINGS;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(SETTINGS_TITLE.c_str(), centerWidth, 8, TFT_YELLOW, TFT_BLACK);

  SettingsRow rows[SETTINGS_MAX_ROWS];
  uint8_t count = settingsRows(rows);
  settingsScroll = min(settingsScroll, (int)settingsMaxScroll(count));
  uint8_t last = min((int)count, settingsScroll + (int)SETTINGS_VISIBLE_ROWS);
  for (uint8_t i = settingsScroll; i < last; i++) {
    int16_t y = SETTINGS_ROW_TOP + (i - settingsScroll) * SETTINGS_ROW_HEIGHT;
    tft.drawFastHLine(10, y + SETTINGS_ROW_HEIGHT - 1, tft.width() - 20, 0x4228);
    String label;
    String value;
    uint16_t valueColor = TFT_CYAN;
    switch (rows[i]) {
      case ROW_BRIGHTNESS:
        label = SETTINGS_BRIGHTNESS;
        break;
      case ROW_NIGHT_MODE:
        label = SETTINGS_NIGHT_MODE;
        value = appSettings.nightMode ? SETTINGS_ON : SETTINGS_OFF;
        valueColor = appSettings.nightMode ? TFT_GREEN : TFT_LIGHTGREY;
        break;
      case ROW_NIGHT_FROM:
      case ROW_NIGHT_TO: {
        bool from = rows[i] == ROW_NIGHT_FROM;
        char hourText[16];
        snprintf(hourText, sizeof(hourText), "< %02d:%02d >", from ? appSettings.nightFrom : appSettings.nightTo,
                 from ? appSettings.nightFromMinute : appSettings.nightToMinute);
        label = from ? SETTINGS_NIGHT_FROM : SETTINGS_NIGHT_TO;
        value = hourText;
        break;
      }
      case ROW_CLOCK_MODE:
        label = SETTINGS_CLOCK_MODE;
        value = appSettings.nightClock ? SETTINGS_ON : SETTINGS_OFF;
        valueColor = appSettings.nightClock ? TFT_GREEN : TFT_LIGHTGREY;
        break;
      case ROW_CLOCK_FROM:
      case ROW_CLOCK_TO: {
        bool from = rows[i] == ROW_CLOCK_FROM;
        char hourText[16];
        snprintf(hourText, sizeof(hourText), "< %02d:%02d >", from ? appSettings.clockFrom : appSettings.clockTo,
                 from ? appSettings.clockFromMinute : appSettings.clockToMinute);
        label = from ? SETTINGS_CLOCK_FROM : SETTINGS_CLOCK_TO;
        value = hourText;
        break;
      }
      case ROW_UNITS:
        label = SETTINGS_UNITS;
        value = appSettings.metric ? SETTINGS_UNITS_METRIC : SETTINGS_UNITS_IMPERIAL;
        break;
      case ROW_INTERVAL:
        label = SETTINGS_INTERVAL;
        value = String(appSettings.updateMinutes) + " min";
        break;
      case ROW_CALIBRATION:
        label = SETTINGS_CALIBRATION;
        value = SETTINGS_RUN;
        valueColor = TFT_YELLOW;
        break;
      case ROW_WIFI:
        label = SETTINGS_WIFI;
        value = SETTINGS_OPEN;
        valueColor = TFT_YELLOW;
        break;
    }
    ofr.setFontSize(18);
    ofr.drawString(label.c_str(), 12, y + 12, TFT_WHITE, TFT_BLACK);
    if (rows[i] == ROW_BRIGHTNESS) {
      drawBrightnessBar();
    } else {
      ofr.rdrawString(value.c_str(), SCROLL_CONTENT_RIGHT, y + 12, valueColor, TFT_BLACK);
    }
  }

  drawScrollBar(SETTINGS_ROW_TOP, SETTINGS_VISIBLE_ROWS * SETTINGS_ROW_HEIGHT, settingsScroll, settingsMaxScroll(count));

  // one button: back to the menu
  ofr.setFontSize(20);
  tft.drawRoundRect(20, 432, 280, 38, 8, TFT_LIGHTGREY);
  ofr.cdrawString(SETTINGS_BACK.c_str(), centerWidth, 440, TFT_LIGHTGREY, TFT_BLACK);
}

void leaveSettings() {
  // the brightness slider changes the value without saving it on every move
  saveAppSettings();
  if (settingsRefreshNeeded) {
    // the units changed: reload the weather, the main screen is drawn afterwards
    settingsRefreshNeeded = false;
    lastUpdateMillis = 0;
    return;
  }
  drawMenuScreen();
}

// Brightness as a slider: the position along the bar sets the level, live while the finger moves. Returns true if the
// touch is on the brightness row. The bar is drawn again only when the level changes.
bool setBrightnessFromTouch(uint16_t x, uint16_t y) {
#ifdef TFT_BL
  if (y < SETTINGS_ROW_TOP || y >= SETTINGS_ROW_TOP + SETTINGS_ROW_HEIGHT || settingsScroll != 0 ||
      x >= SCROLL_STRIP_X) return false;
  // a little room around the bar so that its ends are easy to hit; the label on the left does nothing
  const int16_t margin = 10;
  if (x < BAR_X - margin) return true;
  int level = 1 + ((int)x - (BAR_X - margin)) * 5 / (BAR_WIDTH + 2 * margin);
  level = constrain(level, 1, 5);
  if (level != appSettings.brightness) {
    appSettings.brightness = level;
    applyBacklight();
    drawBrightnessBar();
  }
  return true;
#else
  return false;
#endif
}

// called while the screen is touched on the settings screen: the brightness slider and the scroll strip react to a
// moving finger
void handleSettingsDrag(uint16_t x, uint16_t y) {
  if (x >= SCROLL_STRIP_X && y >= SETTINGS_ROW_TOP && y < SETTINGS_FOOTER_Y) {
    SettingsRow rows[SETTINGS_MAX_ROWS];
    int maxScroll = settingsMaxScroll(settingsRows(rows));
    int scroll = scrollFromTouch(y, SETTINGS_ROW_TOP, SETTINGS_VISIBLE_ROWS * SETTINGS_ROW_HEIGHT, maxScroll);
    if (maxScroll > 0 && scroll != settingsScroll) {
      settingsScroll = scroll;
      drawSettingsScreen();
    }
    return;
  }
  setBrightnessFromTouch(x, y);
}

void handleSettingsTap(uint16_t x, uint16_t y) {
  if (y >= SETTINGS_FOOTER_Y) {
    // the back button
    leaveSettings();
    return;
  }
  // the scroll strip only scrolls
  if (y < SETTINGS_ROW_TOP || x >= SCROLL_STRIP_X) return;
  SettingsRow rows[SETTINGS_MAX_ROWS];
  uint8_t count = settingsRows(rows);
  uint8_t index = (y - SETTINGS_ROW_TOP) / SETTINGS_ROW_HEIGHT + settingsScroll;
  if (index >= count) return;

  switch (rows[index]) {
    case ROW_BRIGHTNESS:
      // already set while touching, only the saving is left
      setBrightnessFromTouch(x, y);
      saveAppSettings();
      return;
    case ROW_NIGHT_MODE:
      appSettings.nightMode = !appSettings.nightMode;
      break;
    case ROW_NIGHT_FROM:
      timeSettingTarget = TIME_SETTING_NIGHT_FROM;
      timeSettingHour = appSettings.nightFrom;
      timeSettingMinute = appSettings.nightFromMinute;
      drawTimeEditorScreen();
      break;
    case ROW_NIGHT_TO:
      timeSettingTarget = TIME_SETTING_NIGHT_TO;
      timeSettingHour = appSettings.nightTo;
      timeSettingMinute = appSettings.nightToMinute;
      drawTimeEditorScreen();
      break;
    case ROW_CLOCK_MODE:
      appSettings.nightClock = !appSettings.nightClock;
      break;
    case ROW_CLOCK_FROM:
      timeSettingTarget = TIME_SETTING_CLOCK_FROM;
      timeSettingHour = appSettings.clockFrom;
      timeSettingMinute = appSettings.clockFromMinute;
      drawTimeEditorScreen();
      break;
    case ROW_CLOCK_TO:
      timeSettingTarget = TIME_SETTING_CLOCK_TO;
      timeSettingHour = appSettings.clockTo;
      timeSettingMinute = appSettings.clockToMinute;
      drawTimeEditorScreen();
      break;
    case ROW_UNITS:
      appSettings.metric = !appSettings.metric;
      IS_METRIC = appSettings.metric;
      settingsRefreshNeeded = true;
      break;
    case ROW_INTERVAL:
      for (uint8_t i = 0; i < UPDATE_INTERVAL_COUNT; i++) {
        if (UPDATE_INTERVALS[i] == appSettings.updateMinutes) {
          appSettings.updateMinutes = UPDATE_INTERVALS[(i + 1) % UPDATE_INTERVAL_COUNT];
          break;
        }
      }
      break;
    case ROW_CALIBRATION:
      drawCalibrationConfirmScreen();
      return;
    case ROW_WIFI:
      openConfigPortal();
      return;
  }
  if (currentScreen == SCREEN_SETTINGS) {
    saveAppSettings();
    applyBacklight();
    drawSettingsScreen();
  }
}

const int16_t TIME_EDITOR_HOUR_X = 120;
const int16_t TIME_EDITOR_MINUTE_X = 200;
const int16_t TIME_EDITOR_TIME_Y = 196;
const int16_t TIME_EDITOR_UP_Y = 176;
const int16_t TIME_EDITOR_DOWN_Y = 270;
const int16_t TIME_EDITOR_TRIANGLE_SIZE = 12;

String timeSettingLabel() {
  switch (timeSettingTarget) {
    case TIME_SETTING_NIGHT_FROM:
      return SETTINGS_NIGHT_FROM;
    case TIME_SETTING_NIGHT_TO:
      return SETTINGS_NIGHT_TO;
    case TIME_SETTING_CLOCK_FROM:
      return SETTINGS_CLOCK_FROM;
    case TIME_SETTING_CLOCK_TO:
      return SETTINGS_CLOCK_TO;
    default:
      return SETTINGS_TITLE;
  }
}

void drawTimeEditorTriangle(int16_t cx, int16_t cy, bool up) {
  if (up) {
    tft.fillTriangle(cx, cy - TIME_EDITOR_TRIANGLE_SIZE, cx - TIME_EDITOR_TRIANGLE_SIZE, cy + TIME_EDITOR_TRIANGLE_SIZE,
                     cx + TIME_EDITOR_TRIANGLE_SIZE, cy + TIME_EDITOR_TRIANGLE_SIZE, TFT_LIGHTGREY);
    tft.fillTriangle(cx, cy - 5, cx - 7, cy + 7, cx + 7, cy + 7, TFT_BLACK);
  } else {
    tft.fillTriangle(cx, cy + TIME_EDITOR_TRIANGLE_SIZE, cx - TIME_EDITOR_TRIANGLE_SIZE, cy - TIME_EDITOR_TRIANGLE_SIZE,
                     cx + TIME_EDITOR_TRIANGLE_SIZE, cy - TIME_EDITOR_TRIANGLE_SIZE, TFT_LIGHTGREY);
    tft.fillTriangle(cx, cy + 5, cx - 7, cy - 7, cx + 7, cy - 7, TFT_BLACK);
  }
}

void drawTimeEditorScreen() {
  currentScreen = SCREEN_TIME_EDITOR;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(timeSettingLabel().c_str(), centerWidth, 20, TFT_YELLOW, TFT_BLACK);
  tft.drawFastHLine(34, 52, tft.width() - 68, 0x4228);
  tft.drawRoundRect(52, 118, 216, 186, 12, 0x4228);

  drawTimeEditorTriangle(TIME_EDITOR_HOUR_X, TIME_EDITOR_UP_Y, true);
  drawTimeEditorTriangle(TIME_EDITOR_MINUTE_X, TIME_EDITOR_UP_Y, true);
  drawTimeEditorTriangle(TIME_EDITOR_HOUR_X, TIME_EDITOR_DOWN_Y, false);
  drawTimeEditorTriangle(TIME_EDITOR_MINUTE_X, TIME_EDITOR_DOWN_Y, false);

  char timeText[8];
  snprintf(timeText, sizeof(timeText), "%02d:%02d", timeSettingHour, timeSettingMinute);
  ofr.setFontSize(46);
  ofr.cdrawString(timeText, centerWidth, TIME_EDITOR_TIME_Y, TFT_CYAN, TFT_BLACK);

  tft.drawRoundRect(20, 432, 130, 38, 8, TFT_LIGHTGREY);
  tft.drawRoundRect(170, 432, 130, 38, 8, TFT_GREEN);
  ofr.setFontSize(20);
  ofr.cdrawString(SETTINGS_BACK.c_str(), 85, 440, TFT_LIGHTGREY, TFT_BLACK);
  ofr.cdrawString(SETTINGS_SAVE.c_str(), 235, 440, TFT_GREEN, TFT_BLACK);
}

void applyTimeEditorSetting() {
  switch (timeSettingTarget) {
    case TIME_SETTING_NIGHT_FROM:
      appSettings.nightFrom = timeSettingHour;
      appSettings.nightFromMinute = timeSettingMinute;
      break;
    case TIME_SETTING_NIGHT_TO:
      appSettings.nightTo = timeSettingHour;
      appSettings.nightToMinute = timeSettingMinute;
      break;
    case TIME_SETTING_CLOCK_FROM:
      appSettings.clockFrom = timeSettingHour;
      appSettings.clockFromMinute = timeSettingMinute;
      break;
    case TIME_SETTING_CLOCK_TO:
      appSettings.clockTo = timeSettingHour;
      appSettings.clockToMinute = timeSettingMinute;
      break;
    default:
      break;
  }
}

void handleTimeEditorTap(uint16_t x, uint16_t y) {
  if (y >= SETTINGS_FOOTER_Y) {
    if (x >= centerWidth) {
      applyTimeEditorSetting();
      saveAppSettings();
      applyBacklight();
    }
    drawSettingsScreen();
    return;
  }

  bool hourColumn = x < centerWidth;
  if (y >= TIME_EDITOR_UP_Y - 22 && y <= TIME_EDITOR_UP_Y + 22) {
    if (hourColumn) timeSettingHour = (timeSettingHour + 1) % 24;
    else timeSettingMinute = (timeSettingMinute + 1) % 60;
    drawTimeEditorScreen();
    return;
  }
  if (y >= TIME_EDITOR_DOWN_Y - 22 && y <= TIME_EDITOR_DOWN_Y + 22) {
    if (hourColumn) timeSettingHour = (timeSettingHour + 23) % 24;
    else timeSettingMinute = (timeSettingMinute + 59) % 60;
    drawTimeEditorScreen();
  }
}

// Gestures and symbols in groups: HELP_TEXT holds pairs; a pair with an empty second text is a group heading, otherwise
// the first text is where to touch / the symbol (left) and the second what happens / what it means (right). The list
// scrolls with the strip at the right edge when it does not fit.
const int16_t HELP_TOP = 44;
const int16_t HELP_BOTTOM = 440;

bool helpItemIsHeading(uint8_t i) {
  return HELP_TEXT[2 * i + 1].length() == 0;
}

// height of an item; a heading has some space above it unless it is the first one shown
int16_t helpItemHeight(uint8_t i, uint8_t first) {
  if (!helpItemIsHeading(i)) return 23;
  return 28 + (i > first ? 6 : 0);
}

// the first item to show for the list to end at the bottom of the area
int helpMaxScroll() {
  for (uint8_t first = 0; first < HELP_ITEM_COUNT; first++) {
    int16_t total = 0;
    for (uint8_t i = first; i < HELP_ITEM_COUNT; i++) total += helpItemHeight(i, first);
    if (total <= HELP_BOTTOM - HELP_TOP) return first;
  }
  return HELP_ITEM_COUNT - 1;
}

void drawHelpScreen() {
  currentScreen = SCREEN_HELP;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(HELP_TITLE.c_str(), centerWidth, 8, TFT_YELLOW, TFT_BLACK);

  int maxScroll = helpMaxScroll();
  helpScroll = constrain(helpScroll, 0, maxScroll);
  int16_t y = HELP_TOP;
  ofr.setFontSize(16);
  for (uint8_t i = helpScroll; i < HELP_ITEM_COUNT; i++) {
    if (y + helpItemHeight(i, helpScroll) > HELP_BOTTOM) break;
    const String &where = HELP_TEXT[2 * i];
    const String &what = HELP_TEXT[2 * i + 1];
    if (helpItemIsHeading(i)) {
      if (i > helpScroll) y += 6;
      ofr.drawString(where.c_str(), 10, y, TFT_YELLOW, TFT_BLACK);
      tft.drawFastHLine(10, y + 24, SCROLL_CONTENT_RIGHT - 10, 0x4228);
      y += 28;
    } else {
      ofr.drawString(where.c_str(), 10, y, TFT_WHITE, TFT_BLACK);
      ofr.rdrawString(what.c_str(), SCROLL_CONTENT_RIGHT, y, TFT_CYAN, TFT_BLACK);
      y += 23;
    }
  }
  drawScrollBar(HELP_TOP, HELP_BOTTOM - HELP_TOP, helpScroll, maxScroll);
  ofr.setFontSize(14);
  ofr.cdrawString(ABOUT_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
}

// called while the screen is touched on the help screen: the scroll strip follows the finger
void handleHelpDrag(uint16_t x, uint16_t y) {
  if (x < SCROLL_STRIP_X || y < HELP_TOP || y >= HELP_BOTTOM) return;
  int maxScroll = helpMaxScroll();
  int scroll = scrollFromTouch(y, HELP_TOP, HELP_BOTTOM - HELP_TOP, maxScroll);
  if (maxScroll > 0 && scroll != helpScroll) {
    helpScroll = scroll;
    drawHelpScreen();
  }
}

void drawCalibrationConfirmScreen() {
  currentScreen = SCREEN_CONFIRM_CALIBRATION;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(CALIBRATION_QUESTION.c_str(), centerWidth, 110, TFT_YELLOW, TFT_BLACK);
  ofr.setFontSize(16);
  ofr.cdrawString(CALIBRATION_INFO.c_str(), centerWidth, 160, TFT_WHITE, TFT_BLACK);
  tft.drawRoundRect(30, 250, 120, 50, 8, TFT_GREEN);
  tft.drawRoundRect(170, 250, 120, 50, 8, TFT_LIGHTGREY);
  ofr.setFontSize(20);
  ofr.cdrawString(CALIBRATION_YES.c_str(), 90, 263, TFT_GREEN, TFT_BLACK);
  ofr.cdrawString(CALIBRATION_NO.c_str(), 230, 263, TFT_LIGHTGREY, TFT_BLACK);
}

void handleCalibrationConfirmTap(uint16_t x, uint16_t y) {
  if (y < 230 || y > 320) return;
  if (x >= centerWidth) {
    drawSettingsScreen();
    return;
  }
  recalibrateXpt2046(&tft);
  // wait until the last tap of the calibration is over and don't let it press a button
  uint16_t touchX, touchY;
  while (readTouch(&ts, &tft, &touchX, &touchY)) delay(20);
  touchIgnoreUntil = millis() + 600;
  drawSettingsScreen();
}

// Menu: eight tiles in two columns, each with an icon and a label; a tap outside the tiles goes back to the main screen
enum MenuTile { TILE_CALENDAR, TILE_CLOCK, TILE_AIR, TILE_DETAILS, TILE_CHARTS, TILE_SETTINGS, TILE_HELP, TILE_ABOUT,
                TILE_COUNT };
const int16_t MENU_TOP = 44;
const int16_t MENU_MARGIN = 8;
const int16_t MENU_GAP = 8;
const int16_t MENU_TILE_WIDTH = 148;
const int16_t MENU_TILE_HEIGHT = 90;
const uint16_t MENU_TILE_FILL = 0x10A2;
const uint16_t MENU_TILE_COLORS[TILE_COUNT] = {TFT_GREEN, TFT_CYAN, TFT_SKYBLUE, TFT_YELLOW, TFT_ORANGE, TFT_LIGHTGREY,
                                               TFT_MAGENTA, TFT_PINK};

void drawMenuIcon(MenuTile tile, int16_t cx, int16_t cy, uint16_t color) {
  switch (tile) {
    case TILE_CALENDAR:
      tft.drawRoundRect(cx - 16, cy - 14, 32, 30, 3, color);
      tft.fillRect(cx - 16, cy - 14, 32, 8, color);
      tft.fillRect(cx - 9, cy - 18, 3, 8, color);
      tft.fillRect(cx + 6, cy - 18, 3, 8, color);
      for (int16_t row = 0; row < 2; row++) {
        for (int16_t col = 0; col < 3; col++) tft.fillRect(cx - 10 + col * 9, cy - 2 + row * 9, 5, 5, color);
      }
      break;
    case TILE_CLOCK:
      tft.drawCircle(cx, cy, 17, color);
      tft.drawCircle(cx, cy, 16, color);
      tft.drawLine(cx, cy, cx, cy - 11, color);
      tft.drawLine(cx, cy, cx + 8, cy + 4, color);
      tft.fillCircle(cx, cy, 2, color);
      break;
    case TILE_AIR:
      tft.drawFastHLine(cx - 16, cy - 9, 26, color);
      tft.drawFastHLine(cx - 16, cy, 32, color);
      tft.drawFastHLine(cx - 16, cy + 9, 22, color);
      tft.drawCircle(cx + 13, cy - 12, 3, color);
      tft.drawCircle(cx + 19, cy - 3, 3, color);
      tft.drawCircle(cx + 9, cy + 6, 3, color);
      break;
    case TILE_DETAILS:
      // sun and moon
      tft.fillCircle(cx - 8, cy, 8, color);
      tft.fillCircle(cx + 9, cy, 9, color);
      tft.fillCircle(cx + 13, cy - 3, 8, MENU_TILE_FILL);
      break;
    case TILE_CHARTS:
      tft.drawFastVLine(cx - 16, cy - 16, 32, color);
      tft.drawFastHLine(cx - 16, cy + 16, 34, color);
      tft.drawLine(cx - 12, cy + 8, cx - 4, cy - 2, color);
      tft.drawLine(cx - 4, cy - 2, cx + 4, cy + 4, color);
      tft.drawLine(cx + 4, cy + 4, cx + 14, cy - 10, color);
      break;
    case TILE_SETTINGS:
      // a gear: a disc with teeth and a hole
      tft.fillCircle(cx, cy, 11, color);
      tft.fillRect(cx - 3, cy - 16, 6, 6, color);
      tft.fillRect(cx - 3, cy + 10, 6, 6, color);
      tft.fillRect(cx - 16, cy - 3, 6, 6, color);
      tft.fillRect(cx + 10, cy - 3, 6, 6, color);
      tft.fillCircle(cx - 11, cy - 11, 3, color);
      tft.fillCircle(cx + 11, cy - 11, 3, color);
      tft.fillCircle(cx - 11, cy + 11, 3, color);
      tft.fillCircle(cx + 11, cy + 11, 3, color);
      tft.fillCircle(cx, cy, 5, MENU_TILE_FILL);
      break;
    case TILE_HELP:
    case TILE_ABOUT:
      tft.drawCircle(cx, cy, 17, color);
      tft.drawCircle(cx, cy, 16, color);
      ofr.setFontSize(26);
      ofr.cdrawString(tile == TILE_HELP ? "?" : "i", cx, cy - 16, color, MENU_TILE_FILL);
      break;
    default:
      break;
  }
}

const String &menuTileLabel(MenuTile tile) {
  switch (tile) {
    case TILE_CALENDAR: return MENU_CALENDAR;
    case TILE_CLOCK: return MENU_CLOCK;
    case TILE_AIR: return MENU_AIR;
    case TILE_DETAILS: return MENU_DETAILS;
    case TILE_CHARTS: return MENU_CHARTS;
    case TILE_SETTINGS: return SETTINGS_TITLE;
    case TILE_HELP: return MENU_HELP;
    default: return ABOUT_TITLE;
  }
}

void drawMenuScreen() {
  currentScreen = SCREEN_MENU;
  tft.fillScreen(TFT_BLACK);
  ofr.setFontSize(24);
  ofr.cdrawString(MENU_TITLE.c_str(), centerWidth, 8, TFT_YELLOW, TFT_BLACK);
  for (uint8_t i = 0; i < TILE_COUNT; i++) {
    int16_t x = MENU_MARGIN + (i % 2) * (MENU_TILE_WIDTH + MENU_GAP);
    int16_t y = MENU_TOP + (i / 2) * (MENU_TILE_HEIGHT + MENU_GAP);
    uint16_t color = MENU_TILE_COLORS[i];
    tft.fillRoundRect(x, y, MENU_TILE_WIDTH, MENU_TILE_HEIGHT, 8, MENU_TILE_FILL);
    tft.drawRoundRect(x, y, MENU_TILE_WIDTH, MENU_TILE_HEIGHT, 8, color);
    drawMenuIcon((MenuTile)i, x + MENU_TILE_WIDTH / 2, y + 36, color);
    ofr.setFontSize(16);
    ofr.cdrawString(menuTileLabel((MenuTile)i).c_str(), x + MENU_TILE_WIDTH / 2, y + 62, TFT_WHITE, MENU_TILE_FILL);
  }
  ofr.setFontSize(14);
  ofr.cdrawString(MENU_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
}

void handleMenuTap(uint16_t x, uint16_t y) {
  int16_t relX = (int16_t)x - MENU_MARGIN;
  int16_t relY = (int16_t)y - MENU_TOP;
  int16_t col = relX >= 0 ? relX / (MENU_TILE_WIDTH + MENU_GAP) : -1;
  int16_t row = relY >= 0 ? relY / (MENU_TILE_HEIGHT + MENU_GAP) : -1;
  bool onTile = col >= 0 && col < 2 && row >= 0 && row < TILE_COUNT / 2 &&
                relX % (MENU_TILE_WIDTH + MENU_GAP) < MENU_TILE_WIDTH &&
                relY % (MENU_TILE_HEIGHT + MENU_GAP) < MENU_TILE_HEIGHT;
  if (!onTile) {
    drawMainScreen();
    return;
  }
  switch ((MenuTile)(row * 2 + col)) {
    case TILE_CALENDAR:
      calendarMonthOffset = 0;
      drawCalendarScreen();
      break;
    case TILE_CLOCK:
      drawAnalogClockScreen();
      break;
    case TILE_AIR:
      drawAirScreen();
      break;
    case TILE_DETAILS:
      drawDetailsScreen();
      break;
    case TILE_CHARTS:
      drawForecastScreen();
      break;
    case TILE_SETTINGS:
      settingsScroll = 0;
      drawSettingsScreen();
      break;
    case TILE_HELP:
      helpScroll = 0;
      drawHelpScreen();
      break;
    case TILE_ABOUT:
      drawAboutScreen();
      break;
    default:
      break;
  }
}

// Kite shaped hand pointing at the given angle (degrees, clockwise from 12 o'clock); the second colour fills one half for
// a simple 3D look. Drawing it in black erases it.
void drawHand(float degrees, int length, int width, int tail, uint16_t color1, uint16_t color2) {
  struct HandPoint {
    int16_t x;
    int16_t y;
  };
  float radians = degrees * DEG_TO_RAD;
  float s = sinf(radians);
  float c = cosf(radians);
  auto at = [&](float side, float forward) {
    return HandPoint{(int16_t)lroundf(centerWidth + side * c + forward * s),
                     (int16_t)lroundf(ANALOG_CENTER_Y + side * s - forward * c)};
  };
  HandPoint tip = at(0, length);
  HandPoint left = at(-width, 0);
  HandPoint right = at(width, 0);
  HandPoint back = at(0, -tail);
  tft.fillTriangle(tip.x, tip.y, left.x, left.y, back.x, back.y, color2);
  tft.fillTriangle(tip.x, tip.y, right.x, right.y, back.x, back.y, color1);
}

// weekday (colored like on the main screen) and date below the dial
void drawAnalogDate(const struct tm &date) {
  const int16_t y = 352;
  tft.fillRect(0, y - 2, tft.width(), 36, TFT_BLACK);
  ofr.setFontSize(24);
  uint16_t weekdayColor = TFT_GREEN;
  if (date.tm_wday == 0) weekdayColor = COLOR_SUNDAY;
  else if (date.tm_wday == 6) weekdayColor = COLOR_SATURDAY;
  String weekdayText = WEEKDAYS[date.tm_wday];
  strftime(timestampBuffer, sizeof(timestampBuffer), UI_DATE_FORMAT, &date);
  String dateText = String(" ") + timestampBuffer;
  int32_t weekdayWidth = ofr.getTextWidth("%s", weekdayText.c_str());
  int32_t totalWidth = weekdayWidth + ofr.getTextWidth("%s", dateText.c_str());
  int32_t dateX = centerWidth - totalWidth / 2;
  ofr.drawString(weekdayText.c_str(), dateX, y, weekdayColor, TFT_BLACK);
  ofr.drawString(dateText.c_str(), dateX + weekdayWidth, y, TFT_WHITE, TFT_BLACK);
}

// 12, 3, 6 and 9 inside the hour marks (the bits of mask: 0 = 12, 1 = 3, 2 = 6, 3 = 9); the hands pass over them, so
// updateAnalogClock() redraws the ones a hand has crossed
void drawAnalogNumerals(uint8_t mask = 0x0F) {
  const char *labels[] = {"12", "3", "6", "9"};
  const int angles[] = {0, 90, 180, 270};
  const int radius = 100;
  ofr.setFontSize(24);
  for (int i = 0; i < 4; i++) {
    if (!(mask & (1 << i))) continue;
    float radians = angles[i] * DEG_TO_RAD;
    int16_t x = centerWidth + lroundf(radius * sinf(radians));
    int16_t y = ANALOG_CENTER_Y - lroundf(radius * cosf(radians)) - 14;
    ofr.cdrawString(labels[i], x, y, TFT_WHITE, TFT_BLACK);
  }
}

void drawAnalogDial() {
  tft.drawSmoothCircle(centerWidth, ANALOG_CENTER_Y, ANALOG_RADIUS, TFT_DARKGREY, TFT_BLACK);
  tft.drawSmoothCircle(centerWidth, ANALOG_CENTER_Y, ANALOG_RADIUS - 1, TFT_DARKGREY, TFT_BLACK);
  for (int i = 0; i < 60; i++) {
    float radians = i * 6 * DEG_TO_RAD;
    float s = sinf(radians);
    float c = cosf(radians);
    bool hourMark = i % 5 == 0;
    float inner = ANALOG_RADIUS - (hourMark ? 20 : 10);
    float outer = ANALOG_RADIUS - 5;
    if (hourMark) {
      tft.drawWideLine(centerWidth + inner * s, ANALOG_CENTER_Y - inner * c, centerWidth + outer * s,
                       ANALOG_CENTER_Y - outer * c, 4, TFT_WHITE, TFT_BLACK);
    } else {
      tft.drawLine(lroundf(centerWidth + inner * s), lroundf(ANALOG_CENTER_Y - inner * c),
                   lroundf(centerWidth + outer * s), lroundf(ANALOG_CENTER_Y - outer * c), TFT_LIGHTGREY);
    }
  }
  drawAnalogNumerals();
}

void drawAnalogClockScreen() {
  currentScreen = SCREEN_ANALOG;
  tft.fillScreen(TFT_BLACK);
  drawAnalogDial();
  ofr.setFontSize(14);
  ofr.cdrawString(CLOCK_HINT.c_str(), centerWidth, 458, TFT_DARKGREY, TFT_BLACK);
  analogLastSecond = -1;
  analogLastMinute = -1;
  analogLastDay = -1;
  analogHandsDrawn = false;
  updateAnalogClock();
}

// Called as often as possible while the analog clock is shown, redraws only when the second changes. The area covered
// by the hands has nothing else in it, so erasing a hand is drawing it in black.
void updateAnalogClock() {
  const int hourLength = 70, minuteLength = 105, secondLength = 122;
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) return;
  struct tm local;
  localtime_r(&now, &local);
  if (local.tm_sec == analogLastSecond) return;
  analogLastSecond = local.tm_sec;

  const uint16_t light = tft.color565(220, 220, 220);
  const uint16_t dark = tft.color565(150, 150, 150);
  const uint16_t red = tft.color565(250, 80, 80);
  const uint16_t darkRed = tft.color565(200, 0, 0);

  bool minuteChanged = local.tm_min != analogLastMinute;
  // a hand close to 12, 3, 6 or 9 o'clock can cut a piece out of the numeral when it is erased or drawn: the mask has
  // the numeral (0 = 12 ... 3 = 9) near the given hand angle
  auto nearNumerals = [](float degrees) -> uint8_t {
    int rounded = (int)lroundf(degrees);
    int offset = rounded % 90;
    if (offset > 45) offset -= 90;
    if (abs(offset) > 15) return 0;
    return 1 << (((rounded + 45) / 90) % 4);
  };
  uint8_t numeralMask = 0;
  if (analogHandsDrawn) {
    numeralMask = nearNumerals(analogSecondDegrees);
    if (minuteChanged) numeralMask |= nearNumerals(analogMinuteDegrees);
  }
  if (analogHandsDrawn) {
    drawHand(analogSecondDegrees, secondLength, 2, 30, TFT_BLACK, TFT_BLACK);
    if (minuteChanged) {
      drawHand(analogHourDegrees, hourLength, 7, 15, TFT_BLACK, TFT_BLACK);
      drawHand(analogMinuteDegrees, minuteLength, 6, 15, TFT_BLACK, TFT_BLACK);
    }
  }
  if (minuteChanged) {
    analogLastMinute = local.tm_min;
    analogMinuteDegrees = local.tm_min * 6.0f;
    analogHourDegrees = (local.tm_hour % 12) * 30.0f + local.tm_min * 0.5f;
  }
  // the date only changes once a day, drawing the text takes long enough to stop the second hand
  int day = local.tm_year * 366 + local.tm_yday;
  if (day != analogLastDay) {
    analogLastDay = day;
    drawAnalogDate(local);
  }
  analogSecondDegrees = local.tm_sec * 6.0f;

  if (numeralMask) drawAnalogNumerals(numeralMask);
  // the hour and minute hands are redrawn every time because erasing the second hand can cut a piece out of them
  drawHand(analogHourDegrees, hourLength, 7, 15, light, dark);
  drawHand(analogMinuteDegrees, minuteLength, 6, 15, light, dark);
  drawHand(analogSecondDegrees, secondLength, 2, 30, red, darkRed);
  tft.fillCircle(centerWidth, ANALOG_CENTER_Y, 6, light);
  tft.fillCircle(centerWidth, ANALOG_CENTER_Y, 3, red);
  analogHandsDrawn = true;
}

// Night clock: big dark red digits and a small date on black, nothing else; redrawn when the minute changes
void drawNightClockScreen() {
  currentScreen = SCREEN_NIGHT_CLOCK;
  tft.fillScreen(TFT_BLACK);
  nightClockLastMinute = -1;
  nightClockTimeShown = "";
  nightClockDateShown = "";
  updateNightClock();
}

void updateNightClock() {
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) return;
  struct tm local;
  localtime_r(&now, &local);
  if (local.tm_min == nightClockLastMinute) return;
  nightClockLastMinute = local.tm_min;

  String timeText = getCurrentTimestamp(UI_TIME_FORMAT_NO_SECONDS);
  int fontSize = 112;
  ofr.setFontSize(fontSize);
  while (fontSize > 40 && ofr.getTextWidth("%s", timeText.c_str()) > tft.width() - 20) {
    fontSize -= 4;
    ofr.setFontSize(fontSize);
  }
  if (timeText != nightClockTimeShown) {
    // Clear the full vertical extent of the big time digits to avoid ghost pixels at the bottom.
    tft.fillRect(0, 80, tft.width(), 190, TFT_BLACK);
    ofr.cdrawString(timeText.c_str(), centerWidth, 125, tft.color565(210, 210, 210), TFT_BLACK);
    nightClockTimeShown = timeText;
  }

  uint8_t weekday = getCurrentWeekday();
  if (weekday <= 6) {
    String dateText = String(WEEKDAYS[weekday]) + " " + getCurrentTimestamp(UI_DATE_FORMAT);
    if (dateText != nightClockDateShown) {
      // the text is drawn from y=290 and its descenders (and Polish diacritics) reach well below y=310, so clear to the bottom edge
      tft.fillRect(0, 270, tft.width(), tft.height() - 270, TFT_BLACK);
      ofr.setFontSize(24);
      ofr.cdrawString(dateText.c_str(), centerWidth, 290, tft.color565(120, 120, 120), TFT_BLACK);
      nightClockDateShown = dateText;
    }
  }
}

void drawTimeAndDate() {
  // the clock is only part of the main screen, not of the start screen shown while the data is being loaded
  if (currentScreen != SCREEN_MAIN || lastUpdateMillis == 0) return;
  // no clock before the time is synchronized (the weekday would be invalid)
  if (!historyTimeIsValid(time(nullptr))) return;
  uint8_t weekday = getCurrentWeekday();
  if (weekday > 6) return;

  timeSprite.fillSprite(TFT_BLACK);
  ofr.setDrawer(timeSprite);

  // Date: weekday colored (Mon-Fri green, Sat blue, Sun red), rest white; centered as a whole. Same size as the pressure.
  ofr.setFontSize(18);
  uint16_t weekdayColor = TFT_GREEN;
  if (weekday == 0) weekdayColor = COLOR_SUNDAY;
  else if (weekday == 6) weekdayColor = COLOR_SATURDAY;

  String weekdayText = WEEKDAYS[weekday];
  String dateText = " " + getCurrentTimestamp(UI_DATE_FORMAT);
  int32_t weekdayWidth = ofr.getTextWidth("%s", weekdayText.c_str());
  int32_t totalWidth = weekdayWidth + ofr.getTextWidth("%s", dateText.c_str());
  int32_t dateX = centerWidth - totalWidth / 2;
  ofr.drawString(weekdayText.c_str(), dateX, 8, weekdayColor, TFT_BLACK);
  ofr.drawString(dateText.c_str(), dateX + weekdayWidth, 8, TFT_WHITE, TFT_BLACK);

  // Time
  ofr.setFontSize(48);
  // centering that string would look optically odd for 12h times -> manage pos manually
  ofr.drawString(getCurrentTimestamp(UI_TIME_FORMAT).c_str(), timePosX, 33);
  timeSprite.pushSprite(timeSpritePos.x, timeSpritePos.y);

  // set the drawer back since we temporarily changed it to the time sprite above
  ofr.setDrawer(tft);
}

String getWeatherIconName(uint16_t id, bool today) {
  // Weather condition codes: https://openweathermap.org/weather-conditions#Weather-Condition-Codes-2

  // For the 8xx group we also have night versions of the icons.
  // Switch to night icons? This could be written w/o if-else but it'd be less legible.
  if ( today && id/100 == 8) {
    if (today && (currentWeather.observationTime < currentWeather.sunrise ||
                  currentWeather.observationTime > currentWeather.sunset)) {
      id += 1000;
    } else if(!today && false) {
      // NOT-SUPPORTED-YET
      // We currently don't need the night icons for forecast.
      // Hence, we don't even track those properties in the DayForecast struct.
      // forecast->dt[0] < forecast->sunrise || forecast->dt[0] > forecast->sunset
      id += 1000;
    }
  }

  if (id/100 == 2) return "thunderstorm";
  if (id/100 == 3) return "drizzle";
  if (id == 500) return "light-rain";
  if (id == 504) return "extrem-rain";
  else if (id == 511) return "sleet";
  else if (id/100 == 5) return "rain";
  if (id >= 611 && id <= 616) return "sleet";
  else if (id/100 == 6) return "snow";
  if (id/100 == 7) return "fog";
  if (id == 800) return "clear-day";
  if (id >= 801 && id <= 803) return "partly-cloudy-day";
  else if (id/100 == 8) return "cloudy";
  // night icons
  if (id == 1800) return "clear-night";
  if (id == 1801) return "partly-cloudy-night";
  else if (id/100 == 18) return "cloudy";

  return "unknown";
}

void initJpegDecoder() {
    // The JPEG image can be scaled by a factor of 1, 2, 4, or 8 (default: 0)
  TJpgDec.setJpgScale(1);
  // The decoder must be given the exact name of the rendering function
  TJpgDec.setCallback(pushImageToTft);
}

void initOpenFontRender() {
  ofr.loadFont(binaryttf, sizeof(binaryttf));
  ofr.setDrawer(tft);
  ofr.setFontColor(TFT_WHITE);
  ofr.setBackgroundColor(TFT_BLACK);
}


// Function will be called as a callback during decoding of a JPEG file to
// render each block to the TFT.
bool pushImageToTft(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap) {
  // Stop further decoding as image is running off bottom of screen
  if (y >= tft.height()) {
    return 0;
  }

  // Automatically clips the image block rendering at the TFT boundaries.
  tft.pushImage(x, y, w, h, bitmap);

  // Return 1 to decode next block
  return 1;
}

void syncTime() {
  if (initTime()) {
    lastTimeSyncMillis = millis();
    setTimezone(TIMEZONE);
    log_i("Current local time: %s", getCurrentTimestamp(SYSTEM_TIMESTAMP_FORMAT).c_str());
  }
}

void repaint() {
  // the start screen replaces whatever was shown (the analog clock is restored by loop() after a successful update)
  currentScreen = SCREEN_MAIN;
  tft.fillScreen(TFT_BLACK);
  ui.drawLogo();

  ofr.setFontSize(16);
  ofr.cdrawString(APP_NAME, centerWidth, tft.height() - 50);
  ofr.cdrawString(VERSION, centerWidth, tft.height() - 30);

  drawProgress("Łączenie z WiFi...", 10);
  if (WiFi.status() != WL_CONNECTED && weatherLoaded) {
    // while running a lost connection is no reason for the portal: reconnect, or keep the old data and try again later
    WiFi.begin();
    unsigned long waitStart = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - waitStart < 15000) delay(100);
    if (WiFi.status() != WL_CONNECTED) {
      lastAttemptFailed = true;
      scheduleRetry(60000UL);
      drawMainScreen();
      return;
    }
  }
  if (WiFi.status() != WL_CONNECTED) {
    bool firstRun = lastUpdateMillis == 0;
    if (firstRun) {
      // short window right after startup to enter the settings
      ofr.setFontSize(16);
      ofr.cdrawString((TOUCH_TYPE == TOUCH_NONE ? START_HINT_BOOT : START_HINT_TOUCH).c_str(), centerWidth, 300);
      ofr.cdrawString(START_HINT_SETTINGS.c_str(), centerWidth, 322);
    }
    BootAction bootAction = firstRun ? configInputHeld(TOUCH_SETTINGS_HOLD_MS, 4000) : BOOT_NONE;
    if (bootAction == BOOT_CALIBRATION) {
      // the start screen is drawn again afterwards
      runBootAction(bootAction);
      return;
    }
    if (!startWiFi(bootAction == BOOT_PORTAL, drawConfigPortalInfo)) {
      drawProgress("Brak Wi-Fi, ponawiam...", 10);
      delay(5000);
      return;
    }
  }

  if (!isConfigComplete()) {
    startWiFi(true, drawConfigPortalInfo);
    if (!isConfigComplete()) {
      drawProgress("Podaj klucz API i miasto", 10);
      delay(5000);
      return;
    }
    tft.fillScreen(TFT_BLACK);
    ui.drawLogo();
  }

  drawProgress("Synchronizacja czasu...", 30);
  syncTime();
  if (lastTimeSyncMillis == 0) {
    // no clock yet, the screen needs the date: try again instead of continuing without time
    drawProgress("Brak czasu, ponawiam...", 30);
    delay(5000);
    return;
  }

  if (!fetchWeather(true)) {
    lastAttemptFailed = true;
    if (weatherLoaded) {
      // a request failed: the old data stays on the screen and the next try is soon
      scheduleRetry(2 * 60000UL);
      drawMainScreen();
      return;
    }
    // a request failed and there is no older data to show: try again instead of drawing zeros
    drawProgress("Błąd pobierania, ponawiam...", 70);
    delay(5000);
    return;
  }

  drawProgress("Gotowe", 100);
  lastUpdateMillis = millis();

  drawMainScreen();
}

void drawMainScreen() {
  unsigned long drawStart = millis();
  currentScreen = SCREEN_MAIN;
  staleShown = weatherDataStale();
  tft.fillScreen(TFT_BLACK);

  refreshClock(true);
  drawSeparator(90);

  drawCurrentWeather();
  drawSeparator(230);

  drawForecast();
  drawSeparator(355);

  drawAstro();
  refreshClock();
  refreshUpdateBar(true);
  log_i("Main screen drawn in %lu ms", millis() - drawStart);
}

void updateData(boolean updateProgressBar) {
  if(updateProgressBar) drawProgress("Pobieranie pogody...", 70);
  // the gust is missing in the answer when there is none, the library would keep the old value
  currentWeather.windGust = 0;
  OpenWeatherMapCurrent *currentWeatherClient = new OpenWeatherMapCurrent();
  currentWeatherClient->setMetric(IS_METRIC);
  currentWeatherClient->setLanguage(OPEN_WEATHER_MAP_LANGUAGE);
  if (locationIsId()) {
    currentWeatherClient->updateCurrentById(&currentWeather, cfg.apiKey, cfg.location);
  } else {
    currentWeatherClient->updateCurrent(&currentWeather, cfg.apiKey, urlEncode(cfg.location));
  }
  delete currentWeatherClient;
  currentWeatherClient = nullptr;
  log_i("Current weather in %s: %s, %.1f°", currentWeather.cityName.c_str(), currentWeather.description.c_str(), currentWeather.feelsLike);

  if(updateProgressBar) drawProgress("Pobieranie prognozy...", 90);
  OpenWeatherMapForecast *forecastClient = new OpenWeatherMapForecast();
  forecastClient->setMetric(IS_METRIC);
  forecastClient->setLanguage(OPEN_WEATHER_MAP_LANGUAGE);
  forecastClient->setAllowedHours(forecastHoursUtc, sizeof(forecastHoursUtc));
  if (locationIsId()) {
    forecastClient->updateForecastsById(forecasts, cfg.apiKey, cfg.location, NUMBER_OF_FORECASTS);
  } else {
    forecastClient->updateForecasts(forecasts, cfg.apiKey, urlEncode(cfg.location), NUMBER_OF_FORECASTS);
  }
  delete forecastClient;
  forecastClient = nullptr;

  // a failure leaves the previous air quality in place
  updateAirQuality(currentWeather.lat, currentWeather.lon, cfg.apiKey);
}

// Moves the next update to retryMs from now (lastUpdateMillis is the schedule; 0 would mean a full repaint)
void scheduleRetry(unsigned long retryMs) {
  unsigned long intervalMs = appSettings.updateMinutes * 60UL * 1000UL;
  lastUpdateMillis = millis() - intervalMs + retryMs;
  if (lastUpdateMillis == 0) lastUpdateMillis = 1;
}

// Downloads the weather. A failed request leaves the old data in place; returns true if the data is new.
bool fetchWeather(bool showProgress) {
  // static: the arrays are too big for the stack
  static OpenWeatherMapCurrentData previousWeather;
  static OpenWeatherMapForecastData previousForecasts[NUMBER_OF_FORECASTS];
  if (weatherLoaded) {
    previousWeather = currentWeather;
    for (uint8_t i = 0; i < NUMBER_OF_FORECASTS; i++) previousForecasts[i] = forecasts[i];
  }
  // a failed request leaves the old values in place: only a new time stamp proves that the data came from the request
  currentWeather.observationTime = 0;
  for (uint8_t i = 0; i < NUMBER_OF_FORECASTS; i++) forecasts[i].observationTime = 0;

  updateData(showProgress);
  if (currentWeather.observationTime == 0 || forecasts[0].observationTime == 0) {
    if (weatherLoaded) {
      currentWeather = previousWeather;
      for (uint8_t i = 0; i < NUMBER_OF_FORECASTS; i++) forecasts[i] = previousForecasts[i];
    }
    return false;
  }
  // the history is kept in °C whatever the displayed units are
  recordHistory(IS_METRIC ? currentWeather.temp : (currentWeather.temp - 32) / 1.8f, currentWeather.pressure);
  weatherLoaded = true;
  lastSuccessMillis = millis();
  lastSuccessTime = time(nullptr);
  lastAttemptFailed = false;
  return true;
}

// Refreshes the data without the start screen: the old data stays on the screen while it is loaded and when the request
// fails (then the next try is soon). The main screen is drawn again with the new data.
void backgroundUpdate() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.reconnect();
    lastAttemptFailed = true;
    scheduleRetry(60000UL);
    return;
  }
  if (fetchWeather(false)) {
    lastUpdateMillis = millis();
    if (currentScreen == SCREEN_MAIN) drawMainScreen();
  } else {
    lastAttemptFailed = true;
    scheduleRetry(2 * 60000UL);
  }
}
