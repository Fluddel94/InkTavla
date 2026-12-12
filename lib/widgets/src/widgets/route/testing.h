#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <string>

#include "core/fetch_checkpoint.h"
#include "widgets/route/config.h"
#include "widgets/route/trip.h"
#include "widgets/route/widget.h"

namespace widgets::route::testing {

// Answers with *body instead of the network.
class Replay : public Source {
 public:
  const std::string* body = nullptr;
  bool configured() const override { return true; }
  bool fetchRoutes(const Config& config, bool traffic, JsonDocument& doc) override {
    (void)config;
    (void)traffic;
    const bool ok = deserializeJson(doc, *body, DeserializationOption::Filter(responseFilter())) ==
                    DeserializationError::Ok;
    core::fetchCheckpoint();  // like the body reader at the last block
    return ok;
  }
};

// Three routes of 5000 points each with a thousand jams and long road names.
inline std::string largeResponse(int64_t now_s) {
  (void)now_s;
  JsonDocument doc;
  for (int n = 0; n < 3; n++) {
    JsonObject r = doc["routes"].add<JsonObject>();
    r["summary"]["lengthInMeters"] = 99999999;
    r["summary"]["travelTimeInSeconds"] = 999999;
    r["summary"]["trafficDelayInSeconds"] = 99999;
    r["summary"]["noTrafficTravelTimeInSeconds"] = 900000;
    JsonArray points = r["legs"][0]["points"].to<JsonArray>();
    for (int i = 0; i < 5000; i++) {
      JsonObject p = points.add<JsonObject>();
      p["latitude"] = 48.0 + 0.0001 * i + 0.1 * n * (i % 100) / 100;
      p["longitude"] = 11.0 + 0.0002 * i;
    }
    JsonArray sections = r["sections"].to<JsonArray>();
    for (int i = 0; i < 1000; i++) {
      JsonObject s = sections.add<JsonObject>();
      s["startPointIndex"] = i * 4;
      s["endPointIndex"] = i * 4 + 3;
      s["sectionType"] = i % 2 ? "TRAFFIC" : "IMPORTANT_ROAD_STRETCH";
      s["simpleCategory"] = "JAM";
      s["magnitudeOfDelay"] = 3;
      s["delayInSeconds"] = 9999;
      s["roadNumbers"][0]["text"] = std::string(100, 'W');
      s["streetName"]["text"] = std::string(100, 'W');
    }
  }
  std::string out;
  serializeJson(doc, out);
  return out;
}

// For test_widget_settings: reads the section and puts the value kept for a
// field of widget.json into out; false for a field not listed here.
inline bool readSetting(JsonObjectConst section, const std::string& key, JsonVariant out,
                        core::ConfigIssues& issues) {
  const Config c = parseConfig(section, issues);
  if (key == "title") return out.set(c.title);
  if (key == "alternatives") return out.set(c.alternatives);
  if (key == "north_up") return out.set(c.north_up);
  return key.empty();
}

}  // namespace widgets::route::testing
