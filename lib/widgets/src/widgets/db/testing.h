#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <string>

#include "core/fetch_checkpoint.h"
#include "widgets/db/config.h"
#include "widgets/db/departures.h"
#include "widgets/db/widget.h"

namespace widgets::db::testing {

// Answers with *body instead of the network.
class Replay : public Source {
 public:
  const std::string* body = nullptr;
  bool configured() const override { return true; }
  bool fetchBoard(const Config& config, int64_t now_s, JsonDocument& doc) override {
    (void)config;
    (void)now_s;
    const bool ok = deserializeJson(doc, *body, DeserializationOption::Filter(boardFilter())) ==
                    DeserializationError::Ok;
    core::fetchCheckpoint();  // like the body reader at the last block
    return ok;
  }
};

// 2000 departures with very long names, delays and messages.
inline std::string largeResponse(int64_t now_s) {
  (void)now_s;
  const std::string long_name(200, 'W');
  JsonDocument doc;
  for (int i = 0; i < 2000; i++) {
    JsonObject d = doc["departures"].add<JsonObject>();
    d["timeSchedule"] = "2099-12-31T23:59:00+14:00";
    d["time"] = i % 2 ? "2100-01-01T01:38:00+14:00" : "2099-12-31T23:59:00+14:00";
    d["cancelled"] = i % 3 == 0;
    d["messages"].add(1);
    d["platform"]["name"] = long_name;
    d["platformSchedule"]["name"] = "1";
    d["journeyInfo"]["destination"]["evaNumber"] = std::to_string(1000000 + i);
    JsonObject tr = d["transport"].to<JsonObject>();
    tr["type"] = i % 2 ? "CITY_TRAIN" : "HIGH_SPEED_TRAIN";
    tr["category"] = long_name;
    tr["journeyNumber"] = 99999999;
    if (i % 2) tr["line"]["name"] = long_name;
    JsonObject s = doc["stopPlaces"].add<JsonObject>();
    s["evaNumber"] = std::to_string(1000000 + i);
    s["localizedNames"][0]["name"] = long_name + " (" + long_name + ") Gl." + long_name;
  }
  JsonObject m = doc["messages"]["disruptions"].add<JsonObject>();
  m["messageID"] = 1;
  m["descriptions"][0]["text"] = long_name + " " + long_name + "\n" + long_name;
  std::string out;
  serializeJson(doc, out);
  return out;
}

// For test_widget_settings: reads the section and puts the value kept for a
// field of widget.json into out; false for a field not listed here.
inline bool readSetting(JsonObjectConst section, const std::string& key, JsonVariant out,
                        core::ConfigIssues& issues) {
  const Config c = parseConfig(section, issues);
  if (key == "station") return out.set(c.station);
  if (key == "client_id") return out.set(c.client_id);
  if (key == "long_distance") return out.set(c.long_distance);
  if (key == "regional") return out.set(c.regional);
  if (key == "suburban") return out.set(c.suburban);
  if (key == "split") return out.set(c.split);
  if (key == "filter_mode") return out.set(c.filter_mode == FilterMode::kOnly ? "only" : "hide");
  if (key == "time_format") return out.set(c.time_format == TimeFormat::kClock ? "clock" : "delay");
  if (key == "incidents") return out.set(c.incident_lines);
  if (key == "filter") return out.set(c.filter.size());
  return key.empty();
}

}  // namespace widgets::db::testing
