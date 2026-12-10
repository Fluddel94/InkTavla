#pragma once

// Requests to the TomTom Routing API v1, Calculate Route (GET,
// https://docs.tomtom.com/routing-api/). The key is the user's own (NVS
// "tomtom_key", core/secrets.h): it is part of the URL (v1 knows no key
// header), so the URL is never logged (core/http.h logs no URLs) and never
// leaves this file except to TomTom.

#include <string>

#include "widgets/route/config.h"
#include "widgets/route/widget.h"

namespace widgets::route {

// https://api.tomtom.com/routing/1/calculateRoute/{from}:{to}/json?key=..
//   &traffic=true&travelMode=car&routeType=fastest&departAt=now
//   &routeRepresentation=polyline&computeTravelTimeFor=all
//   &sectionType=traffic&sectionType=importantRoadStretch&maxAlternatives=n
// Coordinates with 5 decimals (about 1 m). The key is URL-encoded. Without
// traffic (outside the time window, R5): traffic=false and
// maxAlternatives=0, the fastest route on free roads.
std::string routeUrl(const Config& config, const std::string& key, bool traffic);

#if defined(ARDUINO)
class ApiSource : public Source {
 public:
  // Reads whether a key is set (once; saving one restarts the device).
  void begin();
  bool configured() const override { return configured_; }
  bool fetchRoutes(const Config& config, bool traffic, JsonDocument& doc) override;
  FetchError lastError() const override { return error_; }

 private:
  bool configured_ = false;
  FetchError error_ = FetchError::kNone;
};

// The API of the device, made once (begun before the first source asks
// whether it is set up).
Source* deviceSource();
#endif

}  // namespace widgets::route
