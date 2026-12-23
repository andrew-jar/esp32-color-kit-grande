// SPDX-FileCopyrightText: 2023 ThingPulse Ltd., https://thingpulse.com
// SPDX-License-Identifier: MIT

#pragma once

#include <WiFi.h>
#include <WiFiManager.h>

#include "config.h"
#include "settings.h"

typedef void (*PortalCallback)(const char *apName, const char *apPassword);

/**
 * Connects to the stored WiFi network. If there is none (or it can't be reached), or if forcePortal
 * is set, a configuration portal is opened (AP CONFIG_AP_NAME, http://192.168.4.1) where WiFi and
 * the weather settings can be edited. Blocks until connected, the portal was saved or it timed out.
 *
 * @return true if WiFi is connected afterwards.
 */
bool startWiFi(bool forcePortal = false, PortalCallback onPortalStart = nullptr) {
  WiFiManager wm;
  wm.setDebugOutput(false);
  wm.setConnectTimeout(20);
  // after a power failure the router is often not ready yet: try the stored network a few times before the portal
  wm.setConnectRetries(3);
  wm.setConfigPortalTimeout(CONFIG_PORTAL_TIMEOUT_SECONDS);
  wm.setBreakAfterConfig(true);
  wm.setTitle(APP_NAME);

  WiFiManagerParameter apiKeyParam("apiKey", "OpenWeatherMap API key", cfg.apiKey.c_str(), 40);
  WiFiManagerParameter locationParam("location", "City (e.g. Bytom,PL) or OpenWeatherMap city ID", cfg.location.c_str(), 60);
  wm.addParameter(&apiKeyParam);
  wm.addParameter(&locationParam);

  wm.setSaveParamsCallback([&]() {
    cfg.apiKey = apiKeyParam.getValue();
    cfg.apiKey.trim();
    cfg.location = locationParam.getValue();
    cfg.location.trim();
    saveConfig();
    log_i("Configuration saved.");
  });

  if (onPortalStart != nullptr) {
    wm.setAPCallback([onPortalStart](WiFiManager *) { onPortalStart(CONFIG_AP_NAME, CONFIG_AP_PASSWORD); });
  }

  log_i("Connecting to WiFi...");
  bool connected;
  if (forcePortal) {
    wm.startConfigPortal(CONFIG_AP_NAME, CONFIG_AP_PASSWORD);
    connected = WiFi.status() == WL_CONNECTED;
  } else {
    connected = wm.autoConnect(CONFIG_AP_NAME, CONFIG_AP_PASSWORD);
  }

  if (connected) {
    log_i("...done. SSID: %s, IP: %s, WiFi RSSI: %d.", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    log_w("WiFi not connected.");
  }
  return connected;
}
