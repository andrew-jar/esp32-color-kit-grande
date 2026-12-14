#pragma once

#include <LittleFS.h>

// Temperature and pressure samples of the current weather, kept in RAM and stored in a file in the flash file system,
// so the history survives a power loss.
typedef struct HistorySample {
  uint32_t time;        // UTC, seconds since 1970
  int16_t temperature;  // in tenths of a degree
  uint16_t pressure;    // hPa
} HistorySample;

const char *HISTORY_FILE = "/history.bin";
HistorySample history[HISTORY_MAX_SAMPLES];
uint16_t historyCount = 0;

bool historyTimeIsValid(time_t t) {
  // before the NTP sync the clock starts at 1970
  return t > 1700000000;
}

void saveHistory() {
  File file = LittleFS.open(HISTORY_FILE, "w");
  if (!file) {
    log_e("Can't write %s.", HISTORY_FILE);
    return;
  }
  file.write((const uint8_t *)history, historyCount * sizeof(HistorySample));
  file.close();
}

// A sample is only plausible with a sensible pressure: a failed weather request leaves the data empty (0 hPa, 0 degrees)
// and must not end up in the history. The temperature limits are in tenths of a degree Celsius.
bool historySampleIsValid(int16_t temperature, uint16_t pressure) {
  return pressure >= 800 && pressure <= 1100 && temperature >= -600 && temperature <= 600;
}

void loadHistory() {
  historyCount = 0;
  File file = LittleFS.open(HISTORY_FILE, "r");
  if (!file) {
    log_i("No stored history.");
    return;
  }
  historyCount = file.read((uint8_t *)history, sizeof(history)) / sizeof(HistorySample);
  file.close();

  // remove implausible samples that were stored by an earlier version
  uint16_t kept = 0;
  for (uint16_t i = 0; i < historyCount; i++) {
    if (historySampleIsValid(history[i].temperature, history[i].pressure)) history[kept++] = history[i];
  }
  if (kept != historyCount) {
    log_w("History: %d implausible samples removed.", historyCount - kept);
    historyCount = kept;
    saveHistory();
  }
  log_i("History loaded: %d samples.", historyCount);
}

// Appends the current weather. Skipped while the time isn't synchronized, if the last sample is too recent or if the
// weather data is implausible (e.g. the request failed).
void recordHistory(float temperature, uint16_t pressure) {
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) return;
  int16_t temperatureTenths = (int16_t)roundf(temperature * 10);
  if (!historySampleIsValid(temperatureTenths, pressure)) {
    log_w("History sample skipped, no valid weather data (%.1f, %d hPa).", temperature, pressure);
    return;
  }
  if (historyCount > 0 && (int32_t)(now - history[historyCount - 1].time) < HISTORY_MIN_INTERVAL_SECONDS) return;

  // drop samples older than the history window
  uint16_t first = 0;
  while (first < historyCount && (int32_t)(now - history[first].time) > HISTORY_DAYS * 86400) first++;
  if (historyCount - first >= HISTORY_MAX_SAMPLES) first = historyCount - HISTORY_MAX_SAMPLES + 1;
  if (first > 0) {
    memmove(history, history + first, (historyCount - first) * sizeof(HistorySample));
    historyCount -= first;
  }

  history[historyCount++] = {(uint32_t)now, temperatureTenths, pressure};
  saveHistory();
  log_i("History sample saved (%d stored).", historyCount);
}
