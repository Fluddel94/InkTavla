#include "widgets/route/setup.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/url.h"
#include "widgets/route/column_view.h"

#if defined(ARDUINO)
#include <ctime>

#include "core/http.h"
#include "core/psram.h"
#include "core/secrets.h"
#include "core/syslog.h"
#include "widgets/route/api.h"
#endif

namespace widgets::route {

namespace {

constexpr char kHost[] = "https://api.tomtom.com";

double round5(double v) { return std::round(v * 100000.0) / 100000.0; }

std::string coordinate(double v) {
  char buf[24];
  std::snprintf(buf, sizeof(buf), "%.5f", v);
  return buf;
}

// "Schwabing-Freimann" -> "Schwabing": TomTom's city districts are often
// two quarters joined with a hyphen; the first one says enough.
std::string firstPart(const std::string& name) {
  const size_t dash = name.find('-');
  if (dash == std::string::npos || dash == 0) return name;
  return name.substr(0, dash);
}

void join(std::string& text, const std::string& part) {
  if (part.empty() || text == part) return;
  if (!text.empty()) text += ", ";
  text += part;
}

}  // namespace

std::string searchUrl(const std::string& query, const std::string& key, const std::string& language,
                      const Place& near) {
  std::string url = kHost;
  url += "/search/2/search/" + core::urlEncode(query) + ".json?key=" + core::urlEncode(key);
  url += language == "en" ? "&language=en-GB" : "&language=de-DE";
  url += "&limit=8&typeahead=false";
  if (near.set) {
    url += "&lat=" + coordinate(near.latitude) + "&lon=" + coordinate(near.longitude);
  }
  return url;
}

const JsonDocument& searchFilter() {
  static JsonDocument filter = [] {
    JsonDocument f;
    JsonObject r = f["results"][0].to<JsonObject>();
    r["type"] = true;
    r["poi"]["name"] = true;
    JsonObject a = r["address"].to<JsonObject>();
    for (const char* key : {"streetName", "streetNumber", "municipality", "municipalitySubdivision",
                            "municipalitySecondarySubdivision", "countryCode"}) {
      a[key] = true;
    }
    r["position"]["lat"] = true;
    r["position"]["lon"] = true;
    return f;
  }();
  return filter;
}

std::string placesJson(JsonObjectConst response) {
  JsonDocument out;
  JsonArray list = out.to<JsonArray>();
  for (JsonObjectConst r : response["results"].as<JsonArrayConst>()) {
    JsonObjectConst pos = r["position"];
    if (!pos["lat"].is<double>() || !pos["lon"].is<double>()) continue;
    JsonObjectConst a = r["address"];
    const std::string town = a["municipality"] | "";
    std::string quarter = a["municipalitySecondarySubdivision"] | "";
    if (quarter.empty()) quarter = firstPart(a["municipalitySubdivision"] | "");
    std::string street = a["streetName"] | "";
    const std::string number = a["streetNumber"] | "";
    if (!street.empty() && !number.empty()) street += " " + number;

    std::string name = r["poi"]["name"] | "";
    std::string region;
    if (name.empty())
      name = street;
    else
      join(region, street);
    if (name.empty()) name = quarter.empty() ? town : quarter;
    if (name != quarter) join(region, quarter);
    if (name != town) join(region, town);
    if (name.empty()) continue;

    JsonObject p = list.add<JsonObject>();
    p["name"] = name;
    p["region"] = region;
    p["lat"] = round5(pos["lat"].as<double>());
    p["lon"] = round5(pos["lon"].as<double>());
  }
  std::string text;
  serializeJson(out, text);
  return text;
}

std::string keyTestSearchUrl(const std::string& key) {
  return std::string(kHost) + "/search/2/search/Berlin.json?key=" + core::urlEncode(key) +
         "&limit=1";
}

std::string keyTestRouteUrl(const std::string& key) {
  // Brandenburger Tor -> Alexanderplatz, Berlin.
  return std::string(kHost) +
         "/routing/1/calculateRoute/52.51628,13.37770:52.52192,13.41321/json?key=" +
         core::urlEncode(key) + "&traffic=false&travelMode=car&routeRepresentation=summaryOnly";
}

const char* keyTestPart(int status, bool answer_ok) {
  if (answer_ok) return "ok";
  switch (errorForStatus(status)) {
    case FetchError::kKey:
      return "key";
    case FetchError::kQuota:
      return "quota";
    default:
      return "network";
  }
}

std::string keyTestJson(const char* routing, const char* search) {
  JsonDocument out;
  const bool ok = std::strcmp(routing, "ok") == 0 && std::strcmp(search, "ok") == 0;
  out["ok"] = ok;
  if (!ok) {
    out["routing"] = routing;
    out["search"] = search;
  }
  std::string text;
  serializeJson(out, text);
  return text;
}

bool parsePlace(const std::string& latitude, const std::string& longitude, Place& place) {
  auto number = [](std::string text, double& v) {
    for (char& c : text) {
      if (c == ',') c = '.';
    }
    char* end = nullptr;
    v = std::strtod(text.c_str(), &end);
    return !text.empty() && end != nullptr && *end == '\0' && std::isfinite(v);
  };
  double lat = 0, lon = 0;
  if (!number(latitude, lat) || !number(longitude, lon)) return false;
  if (lat < -90 || lat > 90 || lon < -180 || lon > 180) return false;
  place.latitude = lat;
  place.longitude = lon;
  place.set = true;
  return true;
}

const char* fetchErrorName(FetchError error) {
  switch (error) {
    case FetchError::kKey:
      return "key";
    case FetchError::kQuota:
      return "quota";
    case FetchError::kPlaces:
      return "places";
    case FetchError::kNone:
    case FetchError::kNetwork:
      break;
  }
  return "network";
}

std::string tripJson(const Trip& trip, ui::Language language) {
  JsonDocument out;
  out["ok"] = true;
  JsonArray routes = out["routes"].to<JsonArray>();
  for (const Route& r : trip.routes) {
    JsonObject o = routes.add<JsonObject>();
    o["name"] = routeName(r, language);
    o["travel_s"] = r.travel_s;
    o["delay_s"] = r.delay_s;
    o["no_traffic_s"] = r.no_traffic_s;
    o["length_m"] = r.length_m;
    JsonArray shape = o["shape"].to<JsonArray>();
    for (const ShapePoint& p : r.shape) {
      JsonArray xy = shape.add<JsonArray>();
      xy.add(static_cast<long>(std::lround(p.x)));
      xy.add(static_cast<long>(std::lround(p.y)));
      xy.add(static_cast<long>(std::lround(p.along_m)));
    }
    JsonArray jams = o["jams"].to<JsonArray>();
    for (const Jam& j : r.jams) {
      JsonArray jam = jams.add<JsonArray>();
      jam.add(static_cast<long>(std::lround(j.from_m)));
      jam.add(static_cast<long>(std::lround(j.to_m)));
      jam.add(j.full ? 1 : 0);
    }
  }
  std::string text;
  serializeJson(out, text);
  return text;
}

std::string errorJson(const char* error) {
  JsonDocument out;
  out["ok"] = false;
  out["error"] = error;
  std::string text;
  serializeJson(out, text);
  return text;
}

#if defined(ARDUINO)
namespace {

// The TomTom key typed in on the page (not saved yet), else the saved one.
// Never sent back and never logged.
bool tomtomKey(const std::map<std::string, std::string>& args, std::string& key) {
  key = core::settingsArgument(args, "key");
  if (key.empty()) {
    core::NvsSecretStore secrets;
    secrets.read(kSecret.name, key);
  }
  std::string reason;
  return !key.empty() && core::checkSecret(kSecret.name, key, reason);
}

}  // namespace

void addSettingsRoutes(std::vector<core::SettingsRoute>& routes) {
  // TomTom (route widget, R3): POST, since the key may be in the request.
  routes.push_back({"route/places",
                    [](const auto& args, std::string& json) {
                      const std::string query = core::settingsArgument(args, "q");
                      if (query.size() < 2 || query.size() > 64) {
                        json = "[]";
                        return true;
                      }
                      std::string key;
                      if (!tomtomKey(args, key)) {
                        json = errorJson("no_key");
                        return true;
                      }
                      Place near;
                      parsePlace(core::settingsArgument(args, "near_lat"),
                                 core::settingsArgument(args, "near_lon"), near);
                      JsonDocument doc;
                      core::HttpResult result;
                      if (!core::fetchJsonStream(
                              searchUrl(query, key, core::settingsArgument(args, "lang"), near),
                              doc, searchFilter(), &result)) {
                        const FetchError error = errorForStatus(result.status);
                        if (error == FetchError::kNetwork) return false;
                        json = errorJson(fetchErrorName(error));
                        return true;
                      }
                      json = placesJson(doc.as<JsonObjectConst>());
                      return true;
                    },
                    true});
  // "Schlüssel testen": one search and one short route.
  routes.push_back({"route/keytest",
                    [](const auto& args, std::string& json) {
                      std::string key;
                      if (!tomtomKey(args, key)) {
                        json = errorJson("no_key");
                        return true;
                      }
                      JsonDocument filter;
                      filter["routes"][0]["summary"]["lengthInMeters"] = true;
                      JsonDocument doc;
                      core::HttpResult result;
                      bool ok = core::fetchJsonStream(keyTestRouteUrl(key), doc, filter, &result) &&
                                doc["routes"][0]["summary"]["lengthInMeters"].is<int>();
                      const char* routing = keyTestPart(result.status, ok);
                      filter.clear();
                      filter["results"][0]["type"] = true;
                      doc.clear();
                      result = core::HttpResult{};
                      ok = core::fetchJsonStream(keyTestSearchUrl(key), doc, filter, &result);
                      const char* search = keyTestPart(result.status, ok);
                      core::logInfo("route", "key test: routing %s, search %s", routing, search);
                      json = keyTestJson(routing, search);
                      return true;
                    },
                    true});
  // "Route testen": one request with the places of the form (not saved);
  // the result goes to the page only (TomTom terms, clause 11.4).
  routes.push_back(
      {"route/test",
       [](const auto& args, std::string& json) {
         Config config;
         if (!parsePlace(core::settingsArgument(args, "from_lat"),
                         core::settingsArgument(args, "from_lon"), config.from) ||
             !parsePlace(core::settingsArgument(args, "to_lat"),
                         core::settingsArgument(args, "to_lon"), config.to)) {
           json = errorJson("no_places");
           return true;
         }
         const std::string alternatives = core::settingsArgument(args, "alternatives");
         config.alternatives = alternatives == "0" ? 0 : alternatives == "1" ? 1 : 2;
         std::string key;
         if (!tomtomKey(args, key)) {
           json = errorJson("no_key");
           return true;
         }
         JsonDocument doc(core::jsonAllocator());
         core::HttpResult result;
         Trip trip;
         const int64_t now = static_cast<int64_t>(time(nullptr));
         if (!core::fetchJsonStream(routeUrl(config, key, true), doc, responseFilter(), &result)) {
           const FetchError error = errorForStatus(result.status);
           core::logWarning("route", "route test failed: %s", fetchErrorName(error));
           json = errorJson(fetchErrorName(error));
           return true;
         }
         if (!buildTrip(doc.as<JsonObjectConst>(), config.alternatives, Trip{}, now, trip)) {
           core::logWarning("route", "route test failed: places");
           json = errorJson("places");
           return true;
         }
         doc.clear();
         core::logInfo("route", "route test: works, %u routes",
                       static_cast<unsigned>(trip.routes.size()));
         json = tripJson(trip, ui::languageFromCode(core::settingsArgument(args, "lang")));
         return true;
       },
       true});
}
#endif

}  // namespace widgets::route
