#include "widgets/route/api.h"

#include <cstdio>

#include "core/url.h"

#if defined(ARDUINO)
#include "core/http.h"
#include "core/secrets.h"
#endif

namespace widgets::route {

namespace {

std::string coordinates(const Place& p) {
  char buf[48];
  std::snprintf(buf, sizeof(buf), "%.5f,%.5f", p.latitude, p.longitude);
  return buf;
}

}  // namespace

std::string routeUrl(const Config& config, const std::string& key, bool traffic) {
  std::string url = "https://api.tomtom.com/routing/1/calculateRoute/";
  url += coordinates(config.from) + ":" + coordinates(config.to) + "/json?key=";
  url += core::urlEncode(key);
  url += traffic ? "&traffic=true" : "&traffic=false";
  url +=
      "&travelMode=car&routeType=fastest&departAt=now"
      "&routeRepresentation=polyline&computeTravelTimeFor=all"
      "&sectionType=traffic&sectionType=importantRoadStretch&maxAlternatives=";
  url += std::to_string(traffic ? config.alternatives : 0);
  return url;
}

#if defined(ARDUINO)

void ApiSource::begin() {
  core::NvsSecretStore secrets;
  configured_ = secrets.has(kSecret.name);
}

bool ApiSource::fetchRoutes(const Config& config, bool traffic, JsonDocument& doc) {
  core::NvsSecretStore secrets;
  std::string key;
  if (!secrets.read(kSecret.name, key) || key.empty()) {
    error_ = FetchError::kKey;
    return false;
  }
  core::HttpResult result;
  const bool ok =
      core::fetchJsonStream(routeUrl(config, key, traffic), doc, responseFilter(), &result);
  error_ = ok ? FetchError::kNone : errorForStatus(result.status);
  return ok;
}

Source* deviceSource() {
  static ApiSource api;
  static const bool begun = (api.begin(), true);
  (void)begun;
  return &api;
}
#endif

}  // namespace widgets::route
