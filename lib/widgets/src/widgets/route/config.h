#pragma once

// Configuration of the drive time widget ("Fahrzeit"): section "widgets" ->
// "route" of the configuration file (see docs/configuration.md). The TomTom
// key is a secret (core/secrets.h, NVS "tomtom_key"), never part of the file.

#include <ArduinoJson.h>

#include <string>

#include "core/config.h"
#include "core/scheduler.h"

namespace widgets::route {

// The own TomTom API key (2026-12-04).
inline constexpr core::SecretSpec kSecret = {
    "route", "tomtom_key", "TomTom key", {"key", "api_key", "tomtom_key"}};

struct Place {
  std::string name;  // the search hit, shown on the settings page
  double latitude = 0;
  double longitude = 0;
  bool set = false;  // both coordinates valid
};

// Default window: Monday to Friday 6:00-9:30 (2026-12-04).
core::TimeWindow defaultWindow();

struct Config {
  Place from;
  Place to;
  // Column title next to the car, the name of the goal; empty = "Arbeit" /
  // "Work" in the display language (2026-12-05).
  std::string title;
  // Alternatives besides TomTom's suggestion, 0..2.
  int alternatives = 2;
  // Days and hours with updates; "always" = the whole week.
  core::TimeWindow window = defaultWindow();
  // Map with north at the top instead of turned so that start -> goal
  // points right.
  bool north_up = false;
};

// Update interval: every 2 minutes in a window, every 3 minutes if the window
// covers (nearly) the whole day, so the free 20,000 requests a month of
// TomTom are never used up (24 h every 3 min = 14,880 in 31 days).
uint32_t intervalSeconds(const core::TimeWindow& window);

// Reads the section; invalid values are reported under "widgets.route".
Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues);

}  // namespace widgets::route
