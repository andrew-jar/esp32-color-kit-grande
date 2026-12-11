// SPDX-FileCopyrightText: 2023 ThingPulse Ltd., https://thingpulse.com
// SPDX-License-Identifier: MIT

#include <LittleFS.h>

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

const int16_t centerWidth = tft.width() / 2;

OpenWeatherMapCurrentData currentWeather;
OpenWeatherMapForecastData forecasts[NUMBER_OF_FORECASTS];

Scheduler scheduler;



// ----------------------------------------------------------------------------
// Function prototypes (declarations)
// ----------------------------------------------------------------------------
bool confirmTouchCalibration();
bool configInputHeld(uint32_t bootHoldMs, uint32_t touchHoldMs, uint32_t windowMs);
void checkConfigButton();
void checkTouch();
void openConfigPortal();
void drawMainScreen();
void drawAstro();
void drawConfigPortalInfo(const char *apName, const char *apPassword);
void drawCurrentWeather();
void drawForecast();
void drawProgress(const char *text, int8_t percentage);
void drawTimeAndDate();
String getWeatherIconName(uint16_t id, bool today);
void initJpegDecoder();
void initOpenFontRender();
bool pushImageToTft(int16_t x, int16_t y, uint16_t w, uint16_t h, uint16_t *bitmap);
void syncTime();
void repaint();
void updateData(boolean updateProgressBar);


Task clockTask(1000, TASK_FOREVER, &drawTimeAndDate);



// ----------------------------------------------------------------------------
// setup() & loop()
// ----------------------------------------------------------------------------
void setup(void) {
  Serial.begin(115200);
  delay(1000);

  logBanner();
  logMemoryStats();

  loadConfig();
  pinMode(CONFIG_BUTTON_PIN, INPUT_PULLUP);

  initJpegDecoder();
  initTft(&tft);
  timeSprite.createSprite(timeSpritePos.width, timeSpritePos.height);

  initFileSystem();
  initOpenFontRender();
  // after the fonts: the XPT2046 calibration prompt is drawn with them
  initTouchScreen(&ts, &tft, confirmTouchCalibration);
  logDisplayDebugInfo(&tft);

  scheduler.init();
  scheduler.addTask(clockTask);
  clockTask.enable();
  
}

void loop(void) {
  // update if
  // - never (successfully) updated before OR
  // - last sync too far back
  if (lastTimeSyncMillis == 0 ||
      lastUpdateMillis == 0 ||
      (millis() - lastUpdateMillis) > UPDATE_INTERVAL_MINUTES * 60UL * 1000UL) {
    repaint();
  }

  checkConfigButton();
  checkTouch();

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

// Returns true if the BOOT button is held for bootHoldMs or the touch screen for touchHoldMs. A hold has to start within
// windowMs, once started it may continue beyond it.
bool configInputHeld(uint32_t bootHoldMs, uint32_t touchHoldMs, uint32_t windowMs) {
  unsigned long start = millis();
  unsigned long bootSince = 0;
  unsigned long touchSince = 0;
  uint16_t x, y;
  while (true) {
    unsigned long now = millis();
    if (digitalRead(CONFIG_BUTTON_PIN) == LOW) {
      if (bootSince == 0) bootSince = now;
    } else {
      bootSince = 0;
    }
    if (readTouch(&ts, &tft, &x, &y)) {
      if (touchSince == 0) touchSince = now;
    } else {
      touchSince = 0;
    }
    if (bootSince != 0 && now - bootSince >= bootHoldMs) return true;
    if (touchSince != 0 && now - touchSince >= touchHoldMs) return true;
    if (now - start >= windowMs && bootSince == 0 && touchSince == 0) return false;
    delay(20);
  }
}

void openConfigPortal() {
  startWiFi(true, drawConfigPortalInfo);
  // refresh everything, using the (possibly changed) settings
  lastUpdateMillis = 0;
}

// Long press on the BOOT button opens the configuration portal at any time.
void checkConfigButton() {
  if (digitalRead(CONFIG_BUTTON_PIN) == LOW &&
      configInputHeld(CONFIG_BUTTON_HOLD_MS, TOUCH_SETTINGS_HOLD_MS, 500)) {
    openConfigPortal();
  }
}

// Touch screen, evaluated without blocking: a short tap refreshes the weather, a long hold opens the configuration portal.
void checkTouch() {
  const unsigned long MIN_TAP_MS = 40;       // shorter touches are noise
  const unsigned long RELEASE_DEBOUNCE_MS = 100; // the controller may drop out briefly during a press
  static unsigned long touchStart = 0;
  static unsigned long lastTouchSeen = 0;
  static bool hintShown = false;

  uint16_t x, y;
  unsigned long now = millis();
  if (readTouch(&ts, &tft, &x, &y)) {
    lastTouchSeen = now;
    if (touchStart == 0) touchStart = now;
    unsigned long held = now - touchStart;
    if (held >= TOUCH_SETTINGS_HOLD_MS) {
      touchStart = 0;
      hintShown = false;
      openConfigPortal();
    } else if (held > TOUCH_TAP_MAX_MS && !hintShown && lastUpdateMillis != 0) {
      // too long for a tap: tell that holding opens the settings
      hintShown = true;
      ofr.setFontSize(16);
      String hint = "Hold " + String(TOUCH_SETTINGS_HOLD_MS / 1000) + " s for settings";
      ofr.cdrawString(hint.c_str(), centerWidth, tft.height() - 30, TFT_YELLOW, TFT_BLACK);
    }
    return;
  }

  if (touchStart == 0 || now - lastTouchSeen < RELEASE_DEBOUNCE_MS) return;

  unsigned long held = lastTouchSeen - touchStart;
  touchStart = 0;
  if (hintShown) {
    hintShown = false;
    drawMainScreen();
    return;
  }
  bool cooledDown = lastUpdateMillis == 0 || now - lastUpdateMillis >= TOUCH_REFRESH_COOLDOWN_MS;
  if (held >= MIN_TAP_MS && held <= TOUCH_TAP_MAX_MS && cooledDown) {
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

  // Moon icon
  int imageIndex = round(result.moon.age * NUMBER_OF_MOON_IMAGES / LUNAR_MONTH);
  if (imageIndex == NUMBER_OF_MOON_IMAGES) imageIndex = NUMBER_OF_MOON_IMAGES - 1;
  ui.drawBmp("/moon/m-phase-" + String(imageIndex) + ".bmp", centerWidth - 37, 365);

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
  // tft.drawRect(5, 125, 100, 100, 0x4228);

  // condition string
  ofr.setFontSize(24);
  const char *weatherDescriptionText = currentWeather.description.c_str();
#ifdef WEATHER_DESCRIPTION_TEST_TEXT
  weatherDescriptionText = WEATHER_DESCRIPTION_TEST_TEXT;
#endif
  ofr.cdrawString(weatherDescriptionText, centerWidth, 95, TFT_YELLOW, TFT_BLACK);

  // temperature incl. symbol, slightly shifted to the right to find better balance due to the ° symbol
  ofr.setFontSize(48);
  text = String(currentWeather.temp, 1) + "°";
  ofr.cdrawString(text.c_str(), centerWidth + 10, 120);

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
  // tft.drawRect(tft.width() - 80, 125, 75, 75, 0x4228);

  // wind speed
  text = String(currentWeather.windSpeed, 0);
  if (IS_METRIC) text += " m/s";
  else text += " mph";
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

void drawTimeAndDate() {
  timeSprite.fillSprite(TFT_BLACK);
  ofr.setDrawer(timeSprite);

  // Date: weekday colored (Mon-Fri green, Sat blue, Sun red), rest white; centered as a whole
  ofr.setFontSize(16);
  uint8_t weekday = getCurrentWeekday();
  uint16_t weekdayColor = TFT_GREEN;
  if (weekday == 0) weekdayColor = TFT_RED;
  else if (weekday == 6) weekdayColor = TFT_BLUE;

  String weekdayText = WEEKDAYS[weekday];
  String dateText = ", " + getCurrentTimestamp(UI_DATE_FORMAT);
  int32_t weekdayWidth = ofr.getTextWidth("%s", weekdayText.c_str());
  int32_t totalWidth = weekdayWidth + ofr.getTextWidth("%s", dateText.c_str());
  int32_t dateX = centerWidth - totalWidth / 2;
  ofr.drawString(weekdayText.c_str(), dateX, 10, weekdayColor, TFT_BLACK);
  ofr.drawString(dateText.c_str(), dateX + weekdayWidth, 10, TFT_WHITE, TFT_BLACK);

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
  tft.fillScreen(TFT_BLACK);
  ui.drawLogo();

  ofr.setFontSize(16);
  ofr.cdrawString(APP_NAME, centerWidth, tft.height() - 50);
  ofr.cdrawString(VERSION, centerWidth, tft.height() - 30);

  drawProgress("Starting WiFi...", 10);
  if (WiFi.status() != WL_CONNECTED) {
    bool firstRun = lastUpdateMillis == 0;
    if (firstRun) {
      // short window right after startup to enter the settings
      ofr.setFontSize(16);
      String bootHint = "Hold BOOT " + String(CONFIG_BUTTON_HOLD_MS / 1000) + " s";
      if (TOUCH_TYPE == TOUCH_NONE) {
        ofr.cdrawString((bootHint + " for settings").c_str(), centerWidth, 300);
      } else {
        ofr.cdrawString((bootHint + " or touch " + String(TOUCH_SETTINGS_HOLD_MS / 1000) + " s").c_str(), centerWidth, 300);
        ofr.cdrawString("for settings", centerWidth, 322);
      }
    }
    bool wantPortal = firstRun && configInputHeld(CONFIG_BUTTON_HOLD_MS, TOUCH_SETTINGS_HOLD_MS, 4000);
    if (!startWiFi(wantPortal, drawConfigPortalInfo)) {
      drawProgress("WiFi failed, retrying...", 10);
      delay(5000);
      return;
    }
  }

  if (!isConfigComplete()) {
    startWiFi(true, drawConfigPortalInfo);
    if (!isConfigComplete()) {
      drawProgress("Set API key and city", 10);
      delay(5000);
      return;
    }
    tft.fillScreen(TFT_BLACK);
    ui.drawLogo();
  }

  drawProgress("Synchronizing time...", 30);
  syncTime();

  updateData(true);

  drawProgress("Ready", 100);
  lastUpdateMillis = millis();

  drawMainScreen();
}

void drawMainScreen() {
  tft.fillScreen(TFT_BLACK);

  drawTimeAndDate();
  drawSeparator(90);

  drawCurrentWeather();
  drawSeparator(230);

  drawForecast();
  drawSeparator(355);

  drawAstro();
}

void updateData(boolean updateProgressBar) {
  if(updateProgressBar) drawProgress("Updating weather...", 70);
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

  if(updateProgressBar) drawProgress("Updating forecast...", 90);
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
}
