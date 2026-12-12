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

void loadHistory() {
  historyCount = 0;
  File file = LittleFS.open(HISTORY_FILE, "r");
  if (!file) {
    log_i("No stored history.");
    return;
  }
  historyCount = file.read((uint8_t *)history, sizeof(history)) / sizeof(HistorySample);
  file.close();
  log_i("History loaded: %d samples.", historyCount);
}

// Appends the current weather. Skipped while the time isn't synchronized or if the last sample is too recent.
void recordHistory(float temperature, uint16_t pressure) {
  time_t now = time(nullptr);
  if (!historyTimeIsValid(now)) return;
  if (historyCount > 0 && (int32_t)(now - history[historyCount - 1].time) < HISTORY_MIN_INTERVAL_SECONDS) return;

  // drop samples older than the history window
  uint16_t first = 0;
  while (first < historyCount && (int32_t)(now - history[first].time) > HISTORY_DAYS * 86400) first++;
  if (historyCount - first >= HISTORY_MAX_SAMPLES) first = historyCount - HISTORY_MAX_SAMPLES + 1;
  if (first > 0) {
    memmove(history, history + first, (historyCount - first) * sizeof(HistorySample));
    historyCount -= first;
  }

  history[historyCount++] = {(uint32_t)now, (int16_t)roundf(temperature * 10), pressure};
  saveHistory();
  log_i("History sample saved (%d stored).", historyCount);
}
