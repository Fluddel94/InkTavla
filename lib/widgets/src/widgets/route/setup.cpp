#include "widgets/route/setup.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "core/url.h"
#include "widgets/route/column_view.h"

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

}  // namespace widgets::route
