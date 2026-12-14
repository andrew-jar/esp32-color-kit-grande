#pragma once

#include <Arduino.h>
#include <time.h>

#include "namedays_pl.h"

// Polish name days and public holidays for the calendar screen.

// Easter Sunday of a year in the Gregorian calendar (the "anonymous Gregorian" algorithm).
inline void easterSunday(int year, int *month, int *day) {
  int a = year % 19;
  int b = year / 100;
  int c = year % 100;
  int d = b / 4;
  int e = b % 4;
  int f = (b + 8) / 25;
  int g = (b - f + 1) / 3;
  int h = (19 * a + b - d - g + 15) % 30;
  int i = c / 4;
  int k = c % 4;
  int l = (32 + 2 * e + 2 * i - h - k) % 7;
  int m = (a + 11 * h + 22 * l) / 451;
  *month = (h + l - 7 * m + 114) / 31;
  *day = (h + l - 7 * m + 114) % 31 + 1;
}

// Name of the public holiday on the given date (month 1-12), or nullptr. The movable ones are counted from Easter.
inline const char *polishHolidayName(int year, int month, int day) {
  struct FixedHoliday {
    uint8_t month;
    uint8_t day;
    const char *name;
  };
  static const FixedHoliday fixedHolidays[] = {
      {1, 1, "Nowy Rok"},
      {1, 6, "Trzech Króli"},
      {5, 1, "Święto Pracy"},
      {5, 3, "Święto Konstytucji 3 Maja"},
      {8, 15, "Wniebowzięcie NMP"},
      {11, 1, "Wszystkich Świętych"},
      {11, 11, "Święto Niepodległości"},
      {12, 25, "Boże Narodzenie"},
      {12, 26, "Drugi dzień Świąt"},
  };
  for (const FixedHoliday &holiday : fixedHolidays) {
    if (holiday.month == month && holiday.day == day) return holiday.name;
  }
  // Christmas Eve is a public holiday since 2025
  if (month == 12 && day == 24 && year >= 2025) return "Wigilia";

  int easterMonth, easterDay;
  easterSunday(year, &easterMonth, &easterDay);
  struct MovableHoliday {
    int offset;
    const char *name;
  };
  static const MovableHoliday movableHolidays[] = {
      {0, "Wielkanoc"},
      {1, "Poniedziałek Wielkanocny"},
      {49, "Zielone Świątki"},
      {60, "Boże Ciało"},
  };
  for (const MovableHoliday &holiday : movableHolidays) {
    struct tm date = {};
    date.tm_year = year - 1900;
    date.tm_mon = easterMonth - 1;
    date.tm_mday = easterDay + holiday.offset;
    date.tm_hour = 12;
    date.tm_isdst = -1;
    mktime(&date);  // normalizes the day count into a month and a day
    if (date.tm_mon == month - 1 && date.tm_mday == day) return holiday.name;
  }
  return nullptr;
}

// All name days of a date, split over two lines: the first two names, then the rest (e.g. "Adam, Ewa" and ""). The table
// has 29 days in February, so that 29 February has its own entry and 1 March of a common year still finds its own.
inline void namedayLines(int month, int day, String &firstLine, String &secondLine) {
  static const int daysBeforeMonth[] = {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335};
  String names = namedays[daysBeforeMonth[month - 1] + day - 1];
  firstLine = names;
  secondLine = "";
  int firstComma = names.indexOf(',');
  int secondComma = firstComma >= 0 ? names.indexOf(',', firstComma + 1) : -1;
  if (secondComma >= 0) {
    firstLine = names.substring(0, secondComma);
    secondLine = names.substring(secondComma + 1);
  }
  firstLine.replace(",", ", ");
  secondLine.replace(",", ", ");
}
