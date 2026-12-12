#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <sstream>
#include <string>

#include "core/fetch_checkpoint.h"
#include "widgets/mvg/config.h"
#include "widgets/mvg/departures.h"
#include "widgets/mvg/widget.h"

namespace widgets::mvg::testing {

// Answers with *body instead of the network.
class Replay : public Source {
 public:
  const std::string* body = nullptr;
  bool fetchDepartures(const Config& config, JsonDocument& doc) override {
    (void)config;
    std::istringstream input(*body);
    const bool ok = readDepartures(input, doc) == DeserializationError::Ok;
    core::fetchCheckpoint();  // like the body reader at the last block
    return ok;
  }
};

// 2000 departures with very long destinations, delays and messages.
inline std::string largeResponse(int64_t now_s) {
  const std::string long_name(200, 'W');
  JsonDocument doc;
  for (int i = 0; i < 2000; i++) {
    JsonObject d = doc.add<JsonObject>();
    const int64_t planned_ms = (now_s + 60 + i * 30) * 1000;
    d["plannedDepartureTime"] = planned_ms;
    d["realtimeDepartureTime"] = planned_ms + 999 * 60000;
    d["delayInMinutes"] = 999;
    d["realtime"] = true;
    d["cancelled"] = i % 3 == 0;
    d["label"] = i % 2 ? "S1" : "U6";
    d["lineId"] = i % 2 ? "de:mvg:S1:R:S" : "de:mvg:U6:H:U";
    d["transportType"] = i % 2 ? "SBAHN" : "UBAHN";
    d["destination"] = long_name + "/" + long_name;
    d["platform"] = 999;
    JsonObject info = d["infos"].add<JsonObject>();
    info["type"] = "INCIDENT";
    info["message"] = long_name + " " + long_name;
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
  if (key == "name") return out.set(c.name);
  if (key == "time_format")
    return out.set(c.time_format == TimeFormat::kMinutes ? "minutes" : "clock");
  if (key == "incidents") return out.set(c.incident_lines);
  return key.empty();
}

}  // namespace widgets::mvg::testing
