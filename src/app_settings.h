#pragma once

#include <Preferences.h>

#include "settings.h"

// User settings of the settings screen, persisted in NVS flash. The defaults come from settings.h.
struct AppSettings {
  uint8_t brightness = 4;  // 1-5, only used when the backlight pin (TFT_BL) is defined
  bool nightMode = false;  // dims the display between nightFrom and nightTo (local time)
  uint8_t nightFrom = 22;
  uint8_t nightFromMinute = 0;
  uint8_t nightTo = 6;
  uint8_t nightToMinute = 0;
  bool nightClock = false; // between clockFrom and clockTo the main screen is replaced by a dark digital clock
  uint8_t clockFrom = 23;
  uint8_t clockFromMinute = 0;
  uint8_t clockTo = 6;
  uint8_t clockToMinute = 0;
  bool metric = true;
  uint8_t updateMinutes = UPDATE_INTERVAL_MINUTES;
};

AppSettings appSettings;

const char *APP_SETTINGS_NAMESPACE = "app";
const uint8_t UPDATE_INTERVALS[] = {20, 30, 60};
const uint8_t UPDATE_INTERVAL_COUNT = sizeof(UPDATE_INTERVALS);

void loadAppSettings() {
  Preferences prefs;
  prefs.begin(APP_SETTINGS_NAMESPACE, false);
  appSettings.brightness = constrain(prefs.getUChar("brightness", appSettings.brightness), 1, 5);
  appSettings.nightMode = prefs.getBool("night", appSettings.nightMode);
  appSettings.nightFrom = prefs.getUChar("nightFrom", appSettings.nightFrom) % 24;
  appSettings.nightFromMinute = prefs.getUChar("nightFromMin", appSettings.nightFromMinute) % 60;
  appSettings.nightTo = prefs.getUChar("nightTo", appSettings.nightTo) % 24;
  appSettings.nightToMinute = prefs.getUChar("nightToMin", appSettings.nightToMinute) % 60;
  appSettings.nightClock = prefs.getBool("clock", appSettings.nightClock);
  appSettings.clockFrom = prefs.getUChar("clockFrom", appSettings.clockFrom) % 24;
  appSettings.clockFromMinute = prefs.getUChar("clockFromMin", appSettings.clockFromMinute) % 60;
  appSettings.clockTo = prefs.getUChar("clockTo", appSettings.clockTo) % 24;
  appSettings.clockToMinute = prefs.getUChar("clockToMin", appSettings.clockToMinute) % 60;
  appSettings.metric = prefs.getBool("metric", IS_METRIC);
  uint8_t interval = prefs.getUChar("interval", appSettings.updateMinutes);
  for (uint8_t i = 0; i < UPDATE_INTERVAL_COUNT; i++) {
    if (UPDATE_INTERVALS[i] == interval) appSettings.updateMinutes = interval;
  }
  prefs.end();
  IS_METRIC = appSettings.metric;
}

void saveAppSettings() {
  Preferences prefs;
  prefs.begin(APP_SETTINGS_NAMESPACE, false);
  prefs.putUChar("brightness", appSettings.brightness);
  prefs.putBool("night", appSettings.nightMode);
  prefs.putUChar("nightFrom", appSettings.nightFrom);
  prefs.putUChar("nightFromMin", appSettings.nightFromMinute);
  prefs.putUChar("nightTo", appSettings.nightTo);
  prefs.putUChar("nightToMin", appSettings.nightToMinute);
  prefs.putBool("clock", appSettings.nightClock);
  prefs.putUChar("clockFrom", appSettings.clockFrom);
  prefs.putUChar("clockFromMin", appSettings.clockFromMinute);
  prefs.putUChar("clockTo", appSettings.clockTo);
  prefs.putUChar("clockToMin", appSettings.clockToMinute);
  prefs.putBool("metric", appSettings.metric);
  prefs.putUChar("interval", appSettings.updateMinutes);
  prefs.end();
}
