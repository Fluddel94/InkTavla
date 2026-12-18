#pragma once

// Setup help of the DB departures widget on the settings page: the station
// search (GET /api/db/stations?q=…, the built-in list of stations.h),
// "Zugang testen" and "Bahnhof prüfen" (POST /api/db/test); see
// addSettingsRoutes().
// The API key is a secret: only a request header, never part of a reply and
// never logged. The answer of the test goes to the page and is dropped.

#include <string>
#include <vector>

#include "widgets/db/widget.h"

#if defined(ARDUINO)
#include "core/settings_server.h"
#endif

namespace widgets::db {

// The station of the access test when none is given: Frankfurt (Main) Hbf,
// which always has trains.
inline constexpr char kTestStation[] = "8000105";

// Name of an error in a reply ("access", "station", "quota", "network").
const char* fetchErrorName(FetchError error);

// The reply of a test: {"ok":true,"station":"München Hbf"} ("station" is ""
// if the board had no departures and so no name), else {"ok":false,
// "error":"access"}; the errors of the page itself are "no_key",
// "no_client" and "no_time".
std::string testJson(const char* error, const std::string& station);

#if defined(ARDUINO)
// The requests of the settings page for this widget; collected by
// widgets::settingsRoutes().
void addSettingsRoutes(std::vector<core::SettingsRoute>& routes);
#endif

}  // namespace widgets::db
