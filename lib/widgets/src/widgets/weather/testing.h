#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <string>

#include "core/fetch_checkpoint.h"
#include "widgets/weather/config.h"
#include "widgets/weather/forecast.h"
#include "widgets/weather/widget.h"

namespace widgets::weather::testing {

// Answers with *body instead of the network.
class Replay : public Source {
 public:
  const std::string* body = nullptr;
  bool fetchForecast(const Config& config, JsonDocument& doc) override {
    (void)config;
    const bool ok = deserializeJson(doc, *body, DeserializationOption::Filter(forecastFilter())) ==
                    DeserializationError::Ok;
    core::fetchCheckpoint();  // like the body reader at the last block
    return ok;
  }
};

// A forecast with 40 days of hours and extreme values.
inline std::string largeResponse(int64_t now_s) {
  JsonDocument doc;
  doc["current"]["time"] = now_s;
  doc["current"]["temperature_2m"] = -28.8;
  doc["current"]["weather_code"] = 95;
  JsonObject h = doc["hourly"].to<JsonObject>();
  for (int i = 0; i < 40 * 24; i++) {
    h["time"].add(now_s - 86400 + i * 3600);
    h["temperature_2m"].add(i % 2 ? 38.8 : -28.8);
    h["precipitation_probability"].add(100);
    h["precipitation"].add(999.9);
    h["sunshine_duration"].add(3600);
    h["wind_gusts_10m"].add(999.9);
    h["weather_code"].add(i % 100);
    h["is_day"].add(i % 2);
  }
  JsonObject d = doc["daily"].to<JsonObject>();
  for (int i = 0; i < 40; i++) {
    d["time"].add(now_s - 86400 + i * 86400);
    d["weather_code"].add(i % 100);
    d["temperature_2m_max"].add(38.8);
    d["temperature_2m_min"].add(-28.8);
    d["precipitation_probability_max"].add(100);
    d["sunrise"].add(now_s);
    d["sunset"].add(now_s + 3600);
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
  return key.empty();
}

}  // namespace widgets::weather::testing
