// The settings of every widget as its widget.json describes them for the
// settings page, against the configuration reader on the display
// (<id>/config.cpp): defaults, values the page offers or lets through, values
// it refuses, and every described key known to the reader. The page and the
// reader are written separately; this test keeps them in step.

#include <unity.h>

#include <cmath>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "widgets/calendar/config.h"
#include "widgets/mvg/config.h"
#include "widgets/registry.h"
#include "widgets/route/config.h"
#include "widgets/weather/config.h"

namespace {

using Parse = std::function<void(JsonObjectConst, core::ConfigIssues&)>;
// The value the reader keeps for a key, as JSON (lists: their length).
using Get = std::function<void(JsonObjectConst, JsonVariant)>;

template <typename Read>
Parse parser(Read read) {
  return [read](JsonObjectConst s, core::ConfigIssues& issues) { read(s, issues); };
}

const std::map<std::string, Parse>& parsers() {
  static const std::map<std::string, Parse> map = {
      {"calendar", parser(widgets::calendar::parseConfig)},
      {"mvg", parser(widgets::mvg::parseConfig)},
      {"route", parser(widgets::route::parseConfig)},
      {"weather", parser(widgets::weather::parseConfig)},
  };
  return map;
}

template <typename Config>
Config parsed(Config (*read)(JsonObjectConst, core::ConfigIssues&), JsonObjectConst s) {
  core::ConfigIssues issues;
  return read(s, issues);
}

const std::map<std::string, Get>& getters() {
  using namespace widgets;
  static const std::map<std::string, Get> map = {
      {"calendar.days",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.days);
       }},
      {"calendar.all_day",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.all_day);
       }},
      {"calendar.past",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.past);
       }},
      {"calendar.location",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.location);
       }},
      {"calendar.more",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.more);
       }},
      {"calendar.wrap",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.wrap);
       }},
      {"calendar.exclude",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).display.exclude.size());
       }},
      {"calendar.refresh_minutes",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(calendar::parseConfig, s).calendar.refresh_minutes);
       }},
      {"mvg.name",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(mvg::parseConfig, s).name); }},
      {"mvg.time_format",
       [](JsonObjectConst s, JsonVariant v) {
         v.set(parsed(mvg::parseConfig, s).time_format == mvg::TimeFormat::kMinutes ? "minutes"
                                                                                    : "clock");
       }},
      {"mvg.incidents",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(mvg::parseConfig, s).incident_lines); }},
      {"route.title",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(route::parseConfig, s).title); }},
      {"route.alternatives",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(route::parseConfig, s).alternatives); }},
      {"route.north_up",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(route::parseConfig, s).north_up); }},
      {"weather.name",
       [](JsonObjectConst s, JsonVariant v) { v.set(parsed(weather::parseConfig, s).name); }},
  };
  return map;
}

std::string text(JsonVariantConst v) {
  std::string out;
  serializeJson(v, out);
  return out;
}

// Issues of the reader for widgets.<id>.<key> (and below it).
std::vector<std::string> issuesFor(const std::string& id, const std::string& key,
                                   JsonObjectConst section) {
  core::ConfigIssues issues;
  parsers().at(id)(section, issues);
  const std::string path = "widgets." + id + (key.empty() ? "" : "." + key);
  std::vector<std::string> out;
  for (const core::ConfigIssue& issue : issues) {
    if (issue.path == path || issue.path.rfind(path + ".", 0) == 0)
      out.push_back(issue.path + ": " + issue.message);
  }
  return out;
}

void expectAccepted(const std::string& id, const std::string& key, JsonDocument& section,
                    JsonVariantConst value) {
  const std::string what = id + "." + key + " = " + text(value);
  const std::vector<std::string> issues = issuesFor(id, key, section.as<JsonObjectConst>());
  TEST_ASSERT_TRUE_MESSAGE(issues.empty(),
                           (what + ": " + (issues.empty() ? "" : issues[0])).c_str());
  JsonDocument kept;
  getters().at(id + "." + key)(section.as<JsonObjectConst>(), kept.to<JsonVariant>());
  TEST_ASSERT_EQUAL_STRING_MESSAGE(text(value).c_str(), text(kept).c_str(), what.c_str());
}

void expectRefused(const std::string& id, const std::string& key, JsonDocument& section) {
  const std::string what = id + "." + key + ": " + text(section);
  TEST_ASSERT_FALSE_MESSAGE(issuesFor(id, key, section.as<JsonObjectConst>()).empty(),
                            what.c_str());
}

JsonDocument readWidgetJson(const std::string& id) {
  std::ifstream file("lib/widgets/src/widgets/" + id + "/widget.json", std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  JsonDocument doc;
  TEST_ASSERT_FALSE_MESSAGE(deserializeJson(doc, buffer.str()), id.c_str());
  return doc;
}

// Fields with a key and places (those in "advanced" only repeat a place).
std::vector<JsonObjectConst> fieldsOf(JsonObjectConst settings) {
  std::vector<JsonObjectConst> out;
  for (JsonObjectConst group : settings["groups"].as<JsonArrayConst>()) {
    for (JsonObjectConst f : group["fields"].as<JsonArrayConst>()) {
      if (!f["key"].isNull() || f["type"] == "place") out.push_back(f);
    }
  }
  return out;
}

void checkField(const std::string& id, JsonObjectConst f) {
  const std::string type = f["type"].as<std::string>();
  const std::string key = f["key"] | "";
  auto with = [&](auto value) {
    JsonDocument doc;
    doc[key] = value;
    return doc;
  };
  if (type == "place") {
    // Latitude -90..90, longitude -180..180 (the page checks the same).
    for (const char* coords : {"[90, 180]", "[-90, -180]", "[90.5, 0]", "[0, 180.5]"}) {
      JsonDocument pair;
      deserializeJson(pair, coords);
      JsonDocument doc;
      JsonObject place = key.empty() ? doc.to<JsonObject>() : doc[key].to<JsonObject>();
      place["latitude"] = pair[0];
      place["longitude"] = pair[1];
      const bool ok = std::abs(pair[0].as<double>()) <= 90 && std::abs(pair[1].as<double>()) <= 180;
      const std::string sub = key.empty() ? "" : key;
      const std::vector<std::string> issues = issuesFor(id, sub, doc.as<JsonObjectConst>());
      TEST_ASSERT_EQUAL_MESSAGE(ok, issues.empty(), (id + " place " + key + " " + coords).c_str());
    }
    return;
  }
  JsonDocument none;
  none.to<JsonObject>();
  auto get = getters().find(id + "." + key);
  TEST_ASSERT_TRUE_MESSAGE(get != getters().end(),
                           ("no getter in this test for " + id + "." + key).c_str());
  // The default: what the reader keeps without the key (a text default is
  // only the page's: the display has its own word for an empty value).
  if (!f["default"].is<JsonObjectConst>()) {
    JsonDocument kept;
    get->second(none.as<JsonObjectConst>(), kept.to<JsonVariant>());
    JsonDocument expected;
    if (type == "text")
      expected.set("");
    else if (type == "list")
      expected.set(0);
    else
      expected.set(f["default"]);
    TEST_ASSERT_EQUAL_STRING_MESSAGE(text(expected).c_str(), text(kept).c_str(),
                                     (id + "." + key + " default").c_str());
  }
  if (type == "switch") {
    for (bool v : {true, false}) {
      JsonDocument doc = with(v);
      expectAccepted(id, key, doc, doc[key]);
    }
    JsonDocument bad = with("x");
    expectRefused(id, key, bad);
  } else if (type == "choice") {
    std::vector<JsonVariantConst> values;
    for (JsonVariantConst c : f["choices"].as<JsonArrayConst>())
      values.push_back(c.is<JsonArrayConst>() ? c[0] : c);
    for (JsonVariantConst v : values) {
      JsonDocument doc = with(v);
      expectAccepted(id, key, doc, doc[key]);
    }
    if (values[0].is<const char*>()) {
      JsonDocument bad = with("x");
      expectRefused(id, key, bad);
    } else {
      int lo = values[0].as<int>(), hi = lo;
      for (JsonVariantConst v : values)
        lo = std::min(lo, v.as<int>()), hi = std::max(hi, v.as<int>());
      std::vector<int> refused = {lo - 1, hi + 1};
      // Without a unit only the listed numbers.
      if (f["unit"].isNull()) {
        for (int n = lo; n <= hi; n++) {
          bool listed = false;
          for (JsonVariantConst v : values) listed = listed || v.as<int>() == n;
          if (!listed) refused.push_back(n);
        }
      }
      for (int n : refused) {
        JsonDocument bad = with(n);
        expectRefused(id, key, bad);
      }
    }
  } else if (type == "text") {
    const size_t max = f["max"];
    JsonDocument doc = with(std::string(max, 'a'));
    expectAccepted(id, key, doc, doc[key]);
    JsonDocument bad = with(std::string(max + 1, 'a'));
    expectRefused(id, key, bad);
  } else if (type == "list") {
    const size_t items = f["max_items"], length = f["max_length"];
    JsonDocument doc;
    for (size_t i = 0; i < items; i++) doc[key].add(std::string(length - 1, 'a') + char('a' + i));
    JsonDocument count;
    count.set(items);
    expectAccepted(id, key, doc, count.as<JsonVariantConst>());
    JsonDocument many = doc;
    many[key].add("more");
    expectRefused(id, key, many);
    JsonDocument longWord;
    longWord[key].add(std::string(length + 1, 'a'));
    expectRefused(id, key, longWord);
  } else {
    TEST_FAIL_MESSAGE(("field type not covered by this test: " + type).c_str());
  }
}

void test_settings_match_the_readers() {
  int widgets = 0;
  for (const widgets::WidgetType& type : widgets::widgetTypes()) {
    const JsonDocument doc = readWidgetJson(type.id);
    JsonObjectConst settings = doc["settings"];
    if (settings.isNull()) continue;
    widgets++;
    JsonDocument all;
    all.to<JsonObject>();
    for (JsonObjectConst f : fieldsOf(settings)) {
      checkField(type.id, f);
      // Every described key with its default together: no issue at all
      // (also no "unknown setting").
      if (f["type"] != "place" && !f["default"].is<JsonObjectConst>())
        all[f["key"].as<std::string>()] = f["default"];
    }
    const std::vector<std::string> issues = issuesFor(type.id, "", all.as<JsonObjectConst>());
    TEST_ASSERT_TRUE_MESSAGE(
        issues.empty(), (type.id + std::string(": ") + (issues.empty() ? "" : issues[0])).c_str());
  }
  TEST_ASSERT_EQUAL(4, widgets);
}

}  // namespace

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_settings_match_the_readers);
  return UNITY_END();
}
