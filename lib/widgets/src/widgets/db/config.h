#pragma once

// Settings of the DB departures widget (section "widgets.db" of the
// configuration). The API key is a secret (NVS), never part of it.

#include <ArduinoJson.h>

#include <string>
#include <vector>

#include "core/config.h"

namespace widgets::db {

// "15:15 +9" (planned time and delay) or "15:24" (actual time).
enum class TimeFormat { kDelay, kClock };

// The words of the filter: hide the departures they match ("show all
// except …") or show only those ("hide all except …").
enum class FilterMode { kHide, kOnly };

struct Config {
  static constexpr int kIncidentMaxLines = 2;
  static constexpr size_t kMaxFilterWords = 10;
  static constexpr size_t kMaxFilterLength = 32;

  std::string station;    // EVA number of the station (7 digits), "" if none
  std::string client_id;  // DB-Client-ID of the user's application
  bool long_distance = true;
  bool regional = true;
  bool suburban = true;
  // In upper case (ui::toUpper), trimmed, without empty words.
  std::vector<std::string> filter;
  FilterMode filter_mode = FilterMode::kHide;
  TimeFormat time_format = TimeFormat::kDelay;
  int incident_lines = 1;  // 0..kIncidentMaxLines
  // Two sections: long-distance, then regional trains with the S-Bahn.
  bool split = false;

  bool anyTrains() const { return long_distance || regional || suburban; }
};

// Reads the widget's section; problems go to issues, invalid values fall
// back to the defaults.
Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues);

}  // namespace widgets::db
