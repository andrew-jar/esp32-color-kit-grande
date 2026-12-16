#pragma once

#include <Arduino.h>
#include <WiFiClient.h>
#include <JsonListener.h>
#include <JsonStreamingParser.h>

// Air quality from the OpenWeatherMap Air Pollution API (the same key as the weather, the location comes from the
// current weather). The levels of PM2.5 and PM10 follow the scale of the Polish Chief Inspectorate of Environmental
// Protection (GIOS): 0 very good ... 5 very bad.
struct AirQualityData {
  bool valid = false;
  uint8_t aqi = 0; // 1-5, the OpenWeatherMap index
  float pm25 = 0;
  float pm10 = 0;
  float no2 = 0;
  float o3 = 0;
  float so2 = 0;
};

AirQualityData airQuality;

const uint8_t AIR_LEVEL_COUNT = 6;
// upper limits (µg/m³) of the levels 0-4, above the last one the level is 5
const float AIR_PM25_LIMITS[AIR_LEVEL_COUNT - 1] = {13, 35, 55, 75, 110};
const float AIR_PM10_LIMITS[AIR_LEVEL_COUNT - 1] = {20, 50, 80, 110, 150};
// NO2, O3 and SO2 (1 hour values); the limits are not verified against the official GIOS description
const float AIR_NO2_LIMITS[AIR_LEVEL_COUNT - 1] = {40, 90, 120, 230, 340};
const float AIR_O3_LIMITS[AIR_LEVEL_COUNT - 1] = {70, 120, 150, 180, 240};
const float AIR_SO2_LIMITS[AIR_LEVEL_COUNT - 1] = {100, 200, 350, 500, 750};

uint8_t airLevel(float value, const float *limits) {
  uint8_t level = 0;
  while (level < AIR_LEVEL_COUNT - 1 && value > limits[level]) level++;
  return level;
}

// the worst level of all the pollutants
uint8_t airOverallLevel(const AirQualityData &data) {
  uint8_t level = max(airLevel(data.pm25, AIR_PM25_LIMITS), airLevel(data.pm10, AIR_PM10_LIMITS));
  level = max(level, airLevel(data.no2, AIR_NO2_LIMITS));
  level = max(level, airLevel(data.o3, AIR_O3_LIMITS));
  return max(level, airLevel(data.so2, AIR_SO2_LIMITS));
}

class AirQualityListener : public JsonListener {
 public:
  AirQualityData result;
  bool gotAqi = false;

  void whitespace(char c) override {}
  void startDocument() override {}
  void key(String key) override { currentKey = key; }
  void value(String value) override {
    if (currentKey == "aqi") {
      result.aqi = value.toInt();
      gotAqi = true;
    } else if (currentKey == "pm2_5") {
      result.pm25 = value.toFloat();
    } else if (currentKey == "pm10") {
      result.pm10 = value.toFloat();
    } else if (currentKey == "no2") {
      result.no2 = value.toFloat();
    } else if (currentKey == "o3") {
      result.o3 = value.toFloat();
    } else if (currentKey == "so2") {
      result.so2 = value.toFloat();
    }
  }
  void endArray() override {}
  void endObject() override {}
  void endDocument() override {}
  void startArray() override {}
  void startObject() override {}

 private:
  String currentKey;
};

// Downloads the current air quality for the location; on a failure the previous data stays. Returns true on success.
bool updateAirQuality(float lat, float lon, const String &apiKey) {
  const char *host = "api.openweathermap.org";
  const unsigned long timeoutMs = 15000;
  if (lat == 0 && lon == 0) return false;

  AirQualityListener listener;
  JsonStreamingParser parser;
  parser.setListener(&listener);

  WiFiClient client;
  if (!client.connect(host, 80)) {
    log_w("Air quality: failed to connect");
    return false;
  }
  // HTTP/1.0: the answer is not sent in chunks, which would break the parser
  client.print("GET /data/2.5/air_pollution?lat=" + String(lat, 4) + "&lon=" + String(lon, 4) + "&appid=" + apiKey +
               " HTTP/1.0\r\nHost: " + host + "\r\nConnection: close\r\n\r\n");

  unsigned long start = millis();
  bool isBody = false;
  while (client.connected() || client.available()) {
    if (millis() - start > timeoutMs) {
      log_w("Air quality: timeout");
      break;
    }
    if (client.available()) {
      char c = client.read();
      if (c == '{' || c == '[') isBody = true;
      if (isBody) parser.parse(c);
    }
    yield();
  }
  client.stop();

  if (!listener.gotAqi || listener.result.aqi < 1 || listener.result.aqi > 5) return false;
  airQuality = listener.result;
  airQuality.valid = true;
  log_i("Air quality: AQI %d, PM2.5 %.1f, PM10 %.1f", airQuality.aqi, airQuality.pm25, airQuality.pm10);
  return true;
}
