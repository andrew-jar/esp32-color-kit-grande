#pragma once

#include <Preferences.h>

#include "settings.h"

// Runtime configuration, editable in the WiFiManager portal and persisted in NVS flash.
struct AppConfig {
  String apiKey;
  String location; // city name ("Bytom,PL") or numeric OpenWeatherMap city ID
};

AppConfig cfg;

const char *CONFIG_NAMESPACE = "weather";

void loadConfig() {
  Preferences prefs;
  prefs.begin(CONFIG_NAMESPACE, false);
  cfg.apiKey = prefs.getString("apiKey", "");
  cfg.location = prefs.getString("location", "");
  prefs.end();
}

void saveConfig() {
  Preferences prefs;
  prefs.begin(CONFIG_NAMESPACE, false);
  prefs.putString("apiKey", cfg.apiKey);
  prefs.putString("location", cfg.location);
  prefs.end();
}

bool isConfigComplete() {
  return cfg.apiKey.length() > 0 && cfg.location.length() > 0;
}

bool locationIsId() {
  if (cfg.location.isEmpty()) return false;
  for (size_t i = 0; i < cfg.location.length(); i++) {
    if (!isDigit(cfg.location[i])) return false;
  }
  return true;
}

// Percent-encodes a city name so it is safe in the OpenWeatherMap URL (spaces, Polish letters, ...).
String urlEncode(const String &text) {
  String encoded;
  const char *hex = "0123456789ABCDEF";
  for (size_t i = 0; i < text.length(); i++) {
    uint8_t c = text[i];
    if (isAlphaNumeric(c) || c == '-' || c == '_' || c == '.' || c == ',') {
      encoded += (char)c;
    } else {
      encoded += '%';
      encoded += hex[c >> 4];
      encoded += hex[c & 15];
    }
  }
  return encoded;
}
