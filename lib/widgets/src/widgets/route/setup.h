#pragma once

// Setup help of the drive time widget on the settings page (R3,
// 2026-12-05): the place search, "Schlüssel testen" and "Route testen"
// (POST /api/route/places, /api/route/keytest, /api/route/test, see
// addSettingsRoutes() in route/setup.cpp). The TomTom key is a secret: it is part of the
// request URLs (TomTom knows no key header for these APIs), never part of a
// reply and never logged. Answers of TomTom are not stored (terms, clause
// 11.4): a test result goes to the page and is dropped.

#include <ArduinoJson.h>

#include <string>
#include <vector>

#include "ui/i18n.h"
#include "widgets/route/config.h"
#include "widgets/route/trip.h"
#include "widgets/route/widget.h"

#if defined(ARDUINO)
#include "core/settings_server.h"
#endif

namespace widgets::route {

// --- Place search (TomTom Search API, Fuzzy Search) ------------------------

// https://api.tomtom.com/search/2/search/<query>.json?key=..&language=de-DE
//   &limit=8&typeahead=false
// near: biases the hits towards this place (the other place of the route),
// if it is set.
std::string searchUrl(const std::string& query, const std::string& key, const std::string& language,
                      const Place& near);

const JsonDocument& searchFilter();

// Hits as JSON for the page: [{"name": "Leopoldstraße 10", "region":
// "Schwabing, München", "lat": 48.15912, "lon": 11.58603}]. The name is the
// POI's name, else street and number, else the place; the region names the
// quarter before the town (TomTom's long city districts like
// "Schwabing-Freimann" only if nothing shorter is known).
std::string placesJson(JsonObjectConst response);

// --- Key test ---------------------------------------------------------------

// One search (a well-known place) and one short route (two fixed points in
// Berlin, without traffic): the key needs both products. Costs one request
// of each allowance.
std::string keyTestSearchUrl(const std::string& key);
std::string keyTestRouteUrl(const std::string& key);

// Result of one part of the key test, from the HTTP status.
const char* keyTestPart(int status, bool answer_ok);

// {"ok":true} if both work, else {"ok":false,"routing":"ok","search":"key"}
// with the parts "ok", "key" (rejected: wrong, or the product not allowed),
// "quota", "network".
std::string keyTestJson(const char* routing, const char* search);

// --- Route test -------------------------------------------------------------

// Place from the text members of the request ("48.137", also "48,137").
// False unless both are numbers in range.
bool parsePlace(const std::string& latitude, const std::string& longitude, Place& place);

// Name of an error in a reply ("key", "quota", "places", "network").
const char* fetchErrorName(FetchError error);

// The routes as the page shows them (like the column): {"ok":true,
// "routes":[{"name":"A99","travel_s":2460,"delay_s":360,
// "no_traffic_s":2100,"length_m":31000,"shape":[[x,y,along],...],
// "jams":[[from,to,full],...]}]}: the simplified shape in whole metres
// (x east, y north of the start, distance along the route), jams from/to
// along the route (full 1: jam, 0: slow traffic). routes[0] is TomTom's
// suggestion. Without times or places: nothing of it is kept.
std::string tripJson(const Trip& trip, ui::Language language);

std::string errorJson(const char* error);

#if defined(ARDUINO)
// The requests of the settings page for this widget (help when setting it
// up); collected by widgets::settingsRoutes().
void addSettingsRoutes(std::vector<core::SettingsRoute>& routes);
#endif

}  // namespace widgets::route
