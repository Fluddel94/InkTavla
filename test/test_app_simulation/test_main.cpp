// The complete main loop without hardware: configuration, widgets, screen
// and display controller with a simulated clock, a simulated MVG source
// (saved API response, failures on demand) and the PNG display. The frames
// are written to .pio/simulation/; the panel images at important moments
// are compared with reference images in test/fixtures/ui/ (update them with
// INKTAVLA_UPDATE_PREVIEWS=1, see test_ui_preview).

#include <unity.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "../support/reference_image.h"
#include "core/config.h"
#include "core/syslog.h"
#include "core/time.h"
#include "hal/png.h"
#include "hal/png_display.h"
#include "widgets/app.h"
#include "widgets/calendar/parser.h"
#include "widgets/calendar/widget.h"
#include "widgets/mvg/departures.h"
#include "widgets/mvg/widget.h"
#include "widgets/route/widget.h"
#include "widgets/weather/forecast.h"
#include "widgets/weather/widget.h"

namespace {

constexpr int64_t kStart = 1792441490;  // 2026-10-19 22:24:50 CEST

class SimClock : public core::Clock {
 public:
  int64_t monotonicMs() const override { return ms; }
  int64_t wallTime() const override { return start + ms / 1000; }
  uint32_t randomNumber() const override { return random; }
  int64_t ms = 0;
  uint32_t random = 0;  // 0: MVG at second 20
  int64_t start = kStart;
};

// MVG source with a saved response; fails on demand like a lost connection.
class FixtureSource : public widgets::mvg::Source {
 public:
  bool fetchDepartures(const widgets::mvg::Config& config, JsonDocument& doc) override {
    requests++;
    last_types = widgets::mvg::transportTypesParam(config);
    if (fail) return false;
    std::ifstream file("test/fixtures/mvg/pasing_20261019.json", std::ios::binary);
    if (widgets::mvg::readDepartures(file, doc) != DeserializationError::Ok) return false;
    // Moved in time for simulations at another time of day.
    for (JsonVariant d : doc.as<JsonArray>()) {
      d["plannedDepartureTime"] = d["plannedDepartureTime"].as<int64_t>() + shift_s * 1000;
    }
    return true;
  }
  bool fetchStationName(const std::string& station, std::string& name) override {
    name_requests++;
    if (fail || name_fail || station != "de:09162:10") return false;
    name = "München-Pasing";
    return true;
  }
  bool fail = false;
  bool name_fail = false;  // only the name request fails
  int requests = 0;
  int name_requests = 0;
  std::string last_types;
  int64_t shift_s = 0;
};

// Weather source with a saved Open-Meteo response: by default the one of
// 2026-10-20 18:30 (hourly values only).
class WeatherFixtureSource : public widgets::weather::Source {
 public:
  bool fetchForecast(const widgets::weather::Config& config, JsonDocument& doc) override {
    (void)config;
    requests++;
    if (fail) return false;
    std::ifstream file("test/fixtures/weather/" + fixture, std::ios::binary);
    if (deserializeJson(doc, file,
                        DeserializationOption::Filter(widgets::weather::forecastFilter())) !=
        DeserializationError::Ok) {
      return false;
    }
    // By default one day earlier, to fit the simulated evening of
    // 2026-10-19.
    doc["current"]["time"] = doc["current"]["time"].as<int64_t>() + shift_s;
    for (const char* list : {"hourly", "daily"}) {
      for (JsonVariant t : doc[list]["time"].as<JsonArray>()) t.set(t.as<int64_t>() + shift_s);
    }
    return true;
  }
  static constexpr int64_t kDay = 86400;
  int64_t shift_s = -kDay;
  std::string fixture = "muenchen_20261020.json";
  bool fail = false;
  int requests = 0;
};

// Calendar source with the hand-written week of test/fixtures/calendar/.
class CalendarFixtureSource : public widgets::calendar::Source {
 public:
  bool configured() const override { return has_address; }
  bool fetchCalendar(widgets::calendar::Parser& parser) override {
    requests++;
    if (fail) return false;
    std::ifstream file("test/fixtures/calendar/" + fixture, std::ios::binary);
    std::stringstream text;
    text << file.rdbuf();
    parser.feed(text.str());
    return true;
  }
  bool has_address = true;
  bool fail = false;
  std::string fixture = "week.ics";
  int requests = 0;
};

// Route widget with an invented answer: one route over the "A99" with a
// jam of 9 minutes on it (TomTom terms 11.4: no real answer is stored).
class RouteFixtureSource : public widgets::route::Source {
 public:
  bool configured() const override { return true; }
  bool fetchRoutes(const widgets::route::Config& config, bool traffic, JsonDocument& doc) override {
    (void)config;
    (void)traffic;
    requests++;
    JsonObject r = doc["routes"].to<JsonArray>().add<JsonObject>();
    r["summary"]["lengthInMeters"] = 22000;
    r["summary"]["travelTimeInSeconds"] = 41 * 60;
    r["summary"]["trafficDelayInSeconds"] = delay_s;
    r["summary"]["noTrafficTravelTimeInSeconds"] = 32 * 60;
    JsonArray points = r["legs"][0]["points"].to<JsonArray>();
    for (int i = 0; i < 20; i++) {
      JsonObject p = points.add<JsonObject>();
      p["latitude"] = 48.10 + 0.01 * i;
      p["longitude"] = 11.50 + 0.004 * i;
    }
    JsonArray sections = r["sections"].to<JsonArray>();
    JsonObject road = sections.add<JsonObject>();
    road["startPointIndex"] = 0;
    road["endPointIndex"] = 19;
    road["sectionType"] = "IMPORTANT_ROAD_STRETCH";
    road["roadNumbers"][0]["text"] = "A99";
    JsonObject jam = sections.add<JsonObject>();
    jam["startPointIndex"] = 6;
    jam["endPointIndex"] = 11;
    jam["sectionType"] = "TRAFFIC";
    jam["simpleCategory"] = "JAM";
    jam["magnitudeOfDelay"] = 2;
    jam["delayInSeconds"] = delay_s;
    return true;
  }
  int delay_s = 540;
  int requests = 0;
};

constexpr char kConfig[] = R"({
  "language": "de",
  "display": {"full_refresh_minutes": 60},
  "widgets": {"mvg": {"station": "de:09162:10", "name": "Pasing", "sections": [
    {"name": "Stadt", "lines": ["S3:H:S", "S4:H:S", "S5:H:S", "S6:H:S", "S8:H:S", "19:H:T"]},
    {"name": "Raus", "lines": ["S3:R:S", "S4:R:S", "S6:R:S", "S8:R:S", "14:H:T", "RB6:H:Z"]}
  ]},
  "weather": {"latitude": 48.137, "longitude": 11.575, "name": "München"}}
})";

struct Rig {
  // calendar_address: whether an iCal address is set (read once, like on the
  // device where saving one restarts it).
  explicit Rig(const char* config_text, const char* name, bool calendar_address = true,
               int64_t start = kStart, uint32_t random = 0)
      : display(800, 480, std::string(".pio/simulation/") + name), app(clock, display, services()) {
    clock.start = start;
    clock.random = random;
    // The saved departures are from kStart; move them to the start time.
    source.shift_s = start - kStart;
    calendar.has_address = calendar_address;
    std::filesystem::remove_all(std::string(".pio/simulation/") + name);
    JsonDocument doc;
    core::ConfigIssues read_issues;
    core::readConfig(config_text, std::char_traits<char>::length(config_text), doc, read_issues);
    app.configure(doc.as<JsonObjectConst>(), issues);
    issues.insert(issues.end(), read_issues.begin(), read_issues.end());
  }

  widgets::Services services() {
    widgets::Services s;
    s.mvg = &source;
    s.weather = &weather;
    s.calendar = &calendar;
    s.route = &route;
    return s;
  }

  // Runs the loop until the given simulated time (ms since start).
  void runUntil(int64_t end_ms) {
    while (clock.ms <= end_ms) {
      const int64_t wait = app.step();
      if (clock.ms + std::max<int64_t>(wait, 1) > end_ms) {
        clock.ms = end_ms + 1;
        break;
      }
      clock.ms += std::max<int64_t>(wait, 1);
    }
  }

  SimClock clock;
  FixtureSource source;
  WeatherFixtureSource weather;
  CalendarFixtureSource calendar;
  RouteFixtureSource route;
  hal::PngDisplay display;
  widgets::App app;
  core::ConfigIssues issues;
};

void checkPanel(const hal::PngDisplay& display, const char* name) {
  test_support::checkPng(display.png(), name);
}

bool contains(const std::vector<hal::Rect>& regions, int x, int y) {
  for (const hal::Rect& r : regions) {
    if (r.x == x && r.y == y) return true;
  }
  return false;
}

}  // namespace

void setUp() {}
void tearDown() { test_support::ignoreIfReferencesWritten(); }

void test_normal_operation_and_refresh_types() {
  Rig rig(kConfig, "normal");
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);

  rig.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, rig.source.requests);
  TEST_ASSERT_EQUAL_STRING("SBAHN,TRAM,BAHN", rig.source.last_types.c_str());
  TEST_ASSERT_EQUAL_size_t(1, rig.display.updates().size());
  TEST_ASSERT_TRUE(rig.display.updates()[0].mode == hal::Refresh::kFull);
  checkPanel(rig.display, "sim_start");

  // 22:25:01: new minute in the header line - one partial refresh of the
  // changed areas only (weather and calendar stay). MVG is fetched at a
  // second between 20 and 45 (spread 0 in the simulation: second 20).
  rig.runUntil(11000);
  TEST_ASSERT_EQUAL_INT(1, rig.source.requests);
  TEST_ASSERT_EQUAL_size_t(2, rig.display.updates().size());
  const hal::PngDisplay::Update& u = rig.display.updates()[1];
  TEST_ASSERT_TRUE(u.mode == hal::Refresh::kPartial);
  TEST_ASSERT_TRUE(contains(u.regions, 0, 0));       // header line with the clock
  TEST_ASSERT_FALSE(contains(u.regions, 313, 205));  // calendar (every 15 minutes)
  TEST_ASSERT_FALSE(contains(u.regions, 553, 205));  // weather (every 30 minutes)

  // 22:25:20: MVG updated; drawn with the next minute, no refresh now.
  rig.runUntil(30000);
  TEST_ASSERT_EQUAL_INT(2, rig.source.requests);
  TEST_ASSERT_EQUAL_size_t(2, rig.display.updates().size());

  // One hour later at least one full refresh against ghosting.
  rig.runUntil(3700000);
  int full = 0;
  for (const auto& update : rig.display.updates()) full += update.mode == hal::Refresh::kFull;
  TEST_ASSERT_EQUAL_INT(2, full);
  // One request per minute, the calendar every 15 minutes.
  TEST_ASSERT_INT_WITHIN(1, 63, rig.source.requests);
  TEST_ASSERT_INT_WITHIN(1, 5, rig.calendar.requests);
}

void test_short_outage_is_bridged_then_age_is_shown() {
  Rig rig(kConfig, "outage");
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(30000);  // 22:25:20 (MVG at second 20), data from then
  rig.source.fail = true;
  rig.app.controller().setNetworkConnected(false);

  // 59 s after the first failure (22:26:20) still no hint, and the lost
  // connection is not shown yet either.
  rig.runUntil(30000 + 59000);
  TEST_ASSERT_TRUE(rig.app.controller().state().network_connected);
  rig.runUntil(30000 + 60000 + 59000);
  TEST_ASSERT_FALSE(rig.app.controller().state().contents.empty());
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kFresh);
  TEST_ASSERT_FALSE(rig.app.controller().state().network_connected);
  // Then the age badge "Stand 22:25".
  rig.runUntil(30000 + 60000 + 61000);
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kStale);
  checkPanel(rig.display, "sim_stale");

  // Back online: the badge disappears with the next successful update.
  rig.source.fail = false;
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(30000 + 60000 + 75000);
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kFresh);
}

// Principle 13: the MVG is asked at a second between 20 and 45, chosen at
// random per start, not by every device at second 1. Its data is drawn with
// the redraw at second 1, so a minute has one panel refresh.
void test_mvg_fetch_is_spread_over_the_minute() {
  const std::vector<core::LogEntry> before = core::systemLog().newest(1);
  const uint32_t seq = before.empty() ? 0 : before[0].seq;
  Rig rig(kConfig, "spread", true, kStart, 13 + 26 * 7);  // 20 + 13
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);  // first data at once (22:24:50)
  TEST_ASSERT_EQUAL_INT(1, rig.source.requests);

  std::string text;
  core::LogEntry e;
  for (uint32_t s = seq; core::systemLog().next(s, e); s = e.seq) {
    if (std::string(e.area) == "mvg") text = e.text;
  }
  TEST_ASSERT_EQUAL_STRING("updates at second 33 of every 60 s", text.c_str());

  // 22:25:01: the clock; the departures are not asked yet.
  rig.runUntil(11000);
  TEST_ASSERT_EQUAL_INT(1, rig.source.requests);
  const size_t updates = rig.display.updates().size();
  rig.runUntil(42000);
  TEST_ASSERT_EQUAL_INT(1, rig.source.requests);
  // 22:25:33: asked, not drawn yet.
  rig.runUntil(43000);
  TEST_ASSERT_EQUAL_INT(2, rig.source.requests);
  rig.runUntil(70000);
  TEST_ASSERT_EQUAL_size_t(updates, rig.display.updates().size());
  // 22:26:01: drawn with the new minute; 22:26:33 asked again.
  rig.runUntil(71000);
  TEST_ASSERT_EQUAL_size_t(updates + 1, rig.display.updates().size());
  rig.runUntil(103000);
  TEST_ASSERT_EQUAL_INT(3, rig.source.requests);

  // A failure is retried after 10 s (22:27:43).
  rig.source.fail = true;
  rig.runUntil(163000);  // 22:27:33 fails
  TEST_ASSERT_EQUAL_INT(4, rig.source.requests);
  rig.source.fail = false;
  rig.runUntil(173000);  // 22:27:43 works again
  TEST_ASSERT_EQUAL_INT(5, rig.source.requests);
  TEST_ASSERT_FALSE(rig.app.controller().state().contents.empty());
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kFresh);

  // KEY1 at second 1 (22:28:01): everything is fetched at once and drawn
  // once with the new data (full refresh), not before the fetch.
  rig.runUntil(190999);  // the clock now stands at 22:28:01, nothing run yet
  const size_t before_key = rig.display.updates().size();
  rig.source.shift_s += 120;  // other departures from now on
  rig.app.controller().requestUpdate();
  rig.app.controller().requestFullRefresh();
  rig.runUntil(191500);
  TEST_ASSERT_EQUAL_INT(6, rig.source.requests);
  TEST_ASSERT_EQUAL_size_t(before_key + 1, rig.display.updates().size());
  TEST_ASSERT_TRUE(rig.display.updates().back().mode == hal::Refresh::kFull);
}

void test_no_connection_from_the_start() {
  // Without Wi-Fi the start screen stays and says so.
  Rig rig(kConfig, "offline");
  rig.app.setStartInfo({"0.1.0", "Heimnetz"});
  rig.source.fail = true;
  rig.runUntil(30000);
  TEST_ASSERT_TRUE(rig.app.controller().starting());
  TEST_ASSERT_FALSE(rig.app.controller().state().contents.empty());
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kWaiting);
  TEST_ASSERT_EQUAL_size_t(1, rig.display.updates().size());
  checkPanel(rig.display, "sim_waiting");

  // Connected: weather and calendar arrive, the departures fail. That is a
  // result too, so the briefing follows at once, with a full refresh.
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(31000);
  TEST_ASSERT_FALSE(rig.app.controller().starting());
  TEST_ASSERT_TRUE(rig.display.updates().back().mode == hal::Refresh::kFull);

  // The connection is lost again: without ever having departures the column
  // shows "Keine Verbindung" once both grace periods are over.
  rig.app.controller().setNetworkConnected(false);
  rig.runUntil(95000);
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kNoData);
  TEST_ASSERT_FALSE(rig.app.controller().state().network_connected);
  checkPanel(rig.display, "sim_no_connection");
}

void test_update_failed() {
  // Connected, but the departures keep failing from the start (e.g. HTTP 509)
  // and the source knows no better reason: after the grace period the column
  // says so and that the device keeps trying.
  Rig rig(kConfig, "update_failed");
  rig.source.fail = true;
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(95000);
  TEST_ASSERT_FALSE(rig.app.controller().state().contents.empty());
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kNoData);
  checkPanel(rig.display, "sim_update_failed");
}

void test_start_screen() {
  // Data at the first connection: the start screen is not even drawn, the
  // first frame is the briefing (in the simulation fetches take no time).
  {
    Rig rig(kConfig, "start_connected");
    rig.app.controller().setNetworkConnected(true);
    rig.runUntil(0);
    TEST_ASSERT_FALSE(rig.app.controller().starting());
    TEST_ASSERT_FALSE(rig.app.controller().state().starting);
  }
  // No Wi-Fi saved: the Wi-Fi setup screen replaces the start screen at once.
  {
    Rig rig(kConfig, "start_no_wifi");
    rig.runUntil(1000);
    TEST_ASSERT_TRUE(rig.app.controller().state().starting);
    core::AccessNotice wifi;
    wifi.mode = core::AccessMode::kWifiNotSetUp;
    rig.app.controller().setAccessNotice(wifi);
    rig.runUntil(2000);
    TEST_ASSERT_FALSE(rig.app.controller().state().starting);
    TEST_ASSERT_TRUE(rig.display.updates().back().mode == hal::Refresh::kFull);
  }
  // The settings page (reopened after saving) does not end it.
  {
    Rig rig(kConfig, "start_settings");
    core::AccessNotice settings;
    settings.mode = core::AccessMode::kSettings;
    settings.code = "482913";
    rig.app.controller().setAccessNotice(settings);
    rig.runUntil(1000);
    TEST_ASSERT_TRUE(rig.app.controller().starting());
  }
}

void test_station_name_from_the_api() {
  // Without "name" the title comes from the API, asked once.
  Rig rig(R"({"widgets": {"mvg": {"station": "de:09162:10"}}})", "name");
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(130000);
  TEST_ASSERT_EQUAL_INT(1, rig.source.name_requests);
  TEST_ASSERT_TRUE(rig.source.requests >= 3);
  checkPanel(rig.display, "sim_station_name");
}

void test_station_name_after_a_failure() {
  // A failed name request is repeated after 1, 2, 4 ... minutes, not
  // with every update and not only an hour later.
  Rig rig(R"({"widgets": {"mvg": {"station": "de:09162:10"}}})", "name_retry");
  rig.source.name_fail = true;
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(250000);
  const int failed = rig.source.name_requests;
  TEST_ASSERT_EQUAL_INT(3, failed);  // at the start, about 1 and 3 minutes later
  rig.source.name_fail = false;
  rig.runUntil(500000);
  TEST_ASSERT_EQUAL_INT(failed + 1, rig.source.name_requests);  // then it works
  rig.runUntil(900000);
  TEST_ASSERT_EQUAL_INT(failed + 1, rig.source.name_requests);  // and is not asked again
}

void test_missing_settings_and_unknown_widget() {
  Rig rig(R"({"layout": {"slots": ["mvg", "clock", "calendar"]}, "language": "en"})", "setup",
          false);  // no iCal address in NVS
  bool unknown = false;
  for (const core::ConfigIssue& i : rig.issues) unknown = unknown || i.path == "layout.slots";
  TEST_ASSERT_TRUE(unknown);
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(120000);
  TEST_ASSERT_EQUAL_INT(0, rig.source.requests);    // no station: nothing fetched
  TEST_ASSERT_EQUAL_INT(0, rig.calendar.requests);  // no address: nothing fetched
  TEST_ASSERT_FALSE(rig.app.controller().state().contents.empty());
  TEST_ASSERT_TRUE(rig.app.controller().state().contents[0].state == core::DataState::kNotSetUp);
  checkPanel(rig.display, "sim_not_set_up");
}

void test_widget_in_a_column_it_does_not_fit() {
  // The departures need 280 px (step M) and band + 3 has only one column
  // of that width: the second one does not fit.
  constexpr char kTwice[] = R"({"layout": {"slots": ["calendar", "mvg", "mvg"]},
    "widgets": {"mvg": {"station": "de:09162:10", "name": "Pasing"},
    "weather": {"latitude": 48.137, "longitude": 11.575}}})";
  Rig rig(kTwice, "does_not_fit");
  int misfits = 0;
  std::string message;
  for (const core::ConfigIssue& i : rig.issues) {
    if (i.path == "layout.slots" && i.message.find("does not fit") != std::string::npos) {
      misfits++;
      message = i.message;
    }
  }
  TEST_ASSERT_EQUAL_INT(1, misfits);
  TEST_ASSERT_EQUAL_STRING("widget \"mvg\" does not fit slot 3 (214 px); it needs 280 px",
                           message.c_str());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  checkPanel(rig.display, "sim_does_not_fit");

  // The check before saving reports the same.
  JsonDocument doc;
  deserializeJson(doc, kTwice);
  core::ConfigIssues issues;
  widgets::validateConfig(doc.as<JsonObjectConst>(), issues);
  TEST_ASSERT_EQUAL_size_t(1, issues.size());
  TEST_ASSERT_EQUAL_STRING(message.c_str(), issues[0].message.c_str());
}

void test_wide_column_from_the_configuration() {
  // The wide column stays where "layout.wide" puts it: the departures of
  // the MVG in another column do not fit there.
  JsonDocument doc;
  deserializeJson(doc, R"({"layout": {"slots": ["mvg", "db", "weather"], "wide": 2},
    "widgets": {"mvg": {"station": "de:09162:10", "name": "Pasing"}}})");
  core::ConfigIssues issues;
  widgets::validateConfig(doc.as<JsonObjectConst>(), issues);
  bool misfit = false;
  for (const core::ConfigIssue& i : issues) {
    misfit = misfit || i.message == "widget \"mvg\" does not fit slot 1 (214 px); it needs 280 px";
  }
  TEST_ASSERT_TRUE(misfit);
}

void test_layout_follows_the_widgets() {
  using widgets::layoutOptions;
  // Band + 3: the wide column is where the widget sits that needs M.
  TEST_ASSERT_EQUAL_INT(3, layoutOptions({"mvg", "calendar", "weather"}).columns);
  TEST_ASSERT_EQUAL_INT(0, layoutOptions({"mvg", "calendar", "weather"}).wide_column);
  TEST_ASSERT_EQUAL_INT(1, layoutOptions({"calendar", "mvg", "weather"}).wide_column);
  TEST_ASSERT_EQUAL_INT(2, layoutOptions({"calendar", "weather", "mvg"}).wide_column);
  // The first of two; none or an unknown widget: the first column.
  TEST_ASSERT_EQUAL_INT(1, layoutOptions({"calendar", "mvg", "mvg"}).wide_column);
  TEST_ASSERT_EQUAL_INT(0, layoutOptions({"calendar", "weather", "weather"}).wide_column);
  TEST_ASSERT_EQUAL_INT(0, layoutOptions({"clock", "weather", "calendar"}).wide_column);
  // "layout.wide" chooses the wide column, also for a widget that needs
  // only S; band + 2 ignores it.
  TEST_ASSERT_EQUAL_INT(1, layoutOptions({"calendar", "db", "weather"}, true, 1).wide_column);
  TEST_ASSERT_EQUAL_INT(2, layoutOptions({"calendar", "weather", "db"}, true, 2).wide_column);
  TEST_ASSERT_EQUAL_INT(2, layoutOptions({"weather", "mvg"}, true, 1).columns);
  // Two entries: band + 2.
  TEST_ASSERT_EQUAL_INT(2, layoutOptions({"weather", "mvg"}).columns);
  TEST_ASSERT_FALSE(layoutOptions({"weather", "mvg"}, false).dividers);
  // Every widget fits from its smallest step on.
  const widgets::WidgetType* mvg = widgets::findWidgetType("mvg");
  TEST_ASSERT_FALSE(mvg->fits(ui::SizeStep::kS));
  TEST_ASSERT_TRUE(mvg->fits(ui::SizeStep::kM));
  TEST_ASSERT_TRUE(mvg->fits(ui::SizeStep::kL));
  TEST_ASSERT_TRUE(widgets::findWidgetType("calendar")->fits(ui::SizeStep::kS));
  TEST_ASSERT_TRUE(mvg->band);
  TEST_ASSERT_TRUE(widgets::findWidgetType("calendar")->band);  // since 2026-11-16
}

void test_settings_page_gets_the_layouts() {
  JsonDocument doc;
  deserializeJson(doc, "{" + widgets::settingsLayoutJson() + "}");
  TEST_ASSERT_EQUAL_size_t(widgets::widgetTypes().size(), doc["widgets"].size());
  // By ID: further widgets may stand anywhere in the list.
  const auto widget = [&doc](const char* id) {
    for (JsonVariant w : doc["widgets"].as<JsonArray>()) {
      if (w["id"] == id) return w;
    }
    return JsonVariant();
  };
  TEST_ASSERT_EQUAL_STRING("M", widget("mvg")["min"]);
  TEST_ASSERT_TRUE(widget("mvg")["band"].as<bool>());
  TEST_ASSERT_TRUE(widget("mvg")["band_alone"].isNull());
  TEST_ASSERT_TRUE(widget("weather")["band_alone"].as<bool>());
  TEST_ASSERT_EQUAL_STRING("S", widget("calendar")["min"]);
  TEST_ASSERT_TRUE(widget("calendar")["band"].as<bool>());
  TEST_ASSERT_TRUE(widget("calendar")["band_default"].is<bool>());  // off by default, 1.1.0
  TEST_ASSERT_FALSE(widget("calendar")["band_default"].as<bool>());
  TEST_ASSERT_TRUE(widget("mvg")["band_default"].isNull());
  TEST_ASSERT_EQUAL_STRING("M", widget("route")["min"]);  // route widget, 2026-12-04
  TEST_ASSERT_TRUE(widget("route")["band"].as<bool>());   // traffic in the band
  TEST_ASSERT_EQUAL_size_t(2, doc["layouts"].size());
  TEST_ASSERT_EQUAL_size_t(3, doc["layouts"][0]["steps"].size());
  TEST_ASSERT_EQUAL_STRING("M", doc["layouts"][0]["steps"][0]);
  TEST_ASSERT_EQUAL_STRING("M", doc["layouts"][0]["wide"]);
  TEST_ASSERT_EQUAL_size_t(2, doc["layouts"][1]["steps"].size());
  TEST_ASSERT_EQUAL_STRING("L", doc["layouts"][1]["steps"][1]);
  TEST_ASSERT_EQUAL_INT(214, doc["steps"]["S"].as<int>());
  TEST_ASSERT_EQUAL_INT(280, doc["steps"]["M"].as<int>());
  TEST_ASSERT_EQUAL_INT(367, doc["steps"]["L"].as<int>());
  TEST_ASSERT_EQUAL_INT(800, doc["screen"]["width"].as<int>());
  TEST_ASSERT_EQUAL_INT(26, doc["screen"]["gap"].as<int>());
}

void test_one_source_for_several_views() {
  // The weather twice: one source, fetched once, drawn in both columns.
  Rig rig(R"({"layout": {"slots": ["mvg", "weather", "weather"]},
    "widgets": {"weather": {"latitude": 48.137, "longitude": 11.575, "name": "München"}}})",
          "shared");
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  TEST_ASSERT_EQUAL_size_t(2, rig.app.sources().size());
  TEST_ASSERT_EQUAL_STRING("mvg", rig.app.sources()[0]->id());
  TEST_ASSERT_EQUAL_STRING("weather", rig.app.sources()[1]->id());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, rig.weather.requests);
  // Both columns show the same picture (the second one 240 px further
  // right).
  const ui::Bitmap& b = rig.app.screen().bitmap();
  int differences = 0, black = 0;
  for (int y = 205; y < 480; y++) {
    for (int x = 326; x < 326 + 214; x++) {
      const bool left = b.get(x, y) == ui::Color::kBlack;
      black += left;
      differences += left != (b.get(x + 240, y) == ui::Color::kBlack);
    }
  }
  TEST_ASSERT_GREATER_THAN(1000, black);
  TEST_ASSERT_EQUAL_INT(0, differences);
}

// Wednesday 2026-10-21 at 07:41:50: the forecast of a morning with values
// every 15 minutes (saved 2026-10-22 07:30, moved back by a day), the week of
// the calendar fixture and the departures moved to that morning.
constexpr int64_t kBriefingMorning = 1792561310;
constexpr char kBriefingConfig[] = R"({
  "language": "de",
  "widgets": {"mvg": {"station": "de:09162:10", "name": "Pasing", "sections": [
    {"name": "Zentrum", "lines": ["S3:H:S", "S4:H:S", "S5:H:S", "S6:H:S", "S8:H:S", "19:H:T"]},
    {"name": "Auswärts", "lines": ["S3:R:S", "S4:R:S", "S6:R:S", "S8:R:S", "14:H:T", "RB6:H:Z"]}
  ]},
  "weather": {"latitude": 48.137, "longitude": 11.575, "name": "München"}}
})";

// Friday 2026-11-27 at 07:41:50 CET: the morning of the pictures in the
// README (tools/frame_screen.py). The same forecast as kBriefingMorning,
// moved to that day at the same local time, and a short calendar with the
// events of kBriefingMorning at the same distance from today.
constexpr int64_t kReadmeMorning = 1795761710;

void useReadmeData(Rig& rig, const char* calendar = "readme.ics") {
  rig.weather.fixture = "muenchen_20261022.json";
  // Saved 2026-10-22 07:30 CEST; 36 days and the hour of summer time later
  // it is 2026-11-27 07:30 CET.
  rig.weather.shift_s = 36 * WeatherFixtureSource::kDay + 3600;
  rig.calendar.fixture = calendar;
}

void test_briefing_morning() {
  Rig rig(kBriefingConfig, "briefing", true, kReadmeMorning);
  useReadmeData(rig);
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);
  // Order of the design: departures, calendar, weather.
  TEST_ASSERT_GREATER_THAN_size_t(2, rig.app.sources().size());
  TEST_ASSERT_EQUAL_STRING("mvg", rig.app.sources()[0]->id());
  TEST_ASSERT_EQUAL_STRING("calendar", rig.app.sources()[1]->id());
  TEST_ASSERT_EQUAL_STRING("weather", rig.app.sources()[2]->id());
  rig.runUntil(0);
  TEST_ASSERT_FALSE(rig.display.updates().empty());
  TEST_ASSERT_TRUE(rig.display.updates()[0].mode == hal::Refresh::kFull);
  checkPanel(rig.display, "sim_briefing_morning");

  // 07:42:01: only the clock and the departures change (minutes).
  rig.runUntil(11000);
  const hal::PngDisplay::Update& u = rig.display.updates().back();
  TEST_ASSERT_TRUE(u.mode == hal::Refresh::kPartial);
  TEST_ASSERT_TRUE(contains(u.regions, 0, 0));       // header line with the clock
  TEST_ASSERT_FALSE(contains(u.regions, 0, 44));     // sentence unchanged
  TEST_ASSERT_FALSE(contains(u.regions, 553, 205));  // weather unchanged

  // Wi-Fi lost after the departures of 07:42:20: shown after 60 s in the
  // header line and in the sentence.
  rig.runUntil(30000);
  rig.app.controller().setNetworkConnected(false);
  rig.weather.fail = true;
  rig.source.fail = true;
  rig.runUntil(30000 + 59000);
  TEST_ASSERT_TRUE(rig.app.controller().state().network_connected);
  rig.runUntil(30000 + 125000);
  TEST_ASSERT_FALSE(rig.app.controller().state().network_connected);
  checkPanel(rig.display, "sim_briefing_offline");
}

void test_access_notices() {
  // Settings page open: its notice replaces the sentence, the columns stay;
  // only the band is refreshed.
  Rig rig(kBriefingConfig, "access", true, kBriefingMorning);
  rig.weather.fixture = "muenchen_20261022.json";
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  core::AccessNotice settings;
  settings.mode = core::AccessMode::kSettings;
  settings.address = "http://192.168.178.45";
  settings.code = "482913";
  settings.qr = "http://192.168.178.45/?code=482913";
  settings.closes_wall_s = kBriefingMorning + 30 * 60;
  const size_t before = rig.display.updates().size();
  rig.app.controller().setAccessNotice(settings);
  rig.runUntil(1000);
  TEST_ASSERT_EQUAL_size_t(before + 1, rig.display.updates().size());
  const hal::PngDisplay::Update& u = rig.display.updates().back();
  TEST_ASSERT_TRUE(u.mode == hal::Refresh::kPartial);
  TEST_ASSERT_TRUE(contains(u.regions, 0, 44));      // band: notice instead of the sentence
  TEST_ASSERT_FALSE(contains(u.regions, 553, 205));  // weather column unchanged
  checkPanel(rig.display, "sim_settings_open");

  // Saved Wi-Fi not reached since the start: the whole screen.
  core::AccessNotice wifi;
  wifi.mode = core::AccessMode::kWifiNotConnected;
  wifi.network = "Heimnetz";
  rig.app.controller().setAccessNotice(wifi);
  rig.app.controller().requestFullRefresh();
  rig.runUntil(2000);
  TEST_ASSERT_TRUE(rig.display.updates().back().mode == hal::Refresh::kFull);
  checkPanel(rig.display, "sim_wifi_missing");

  // No network saved, a setup attempt failed (wrong password?).
  core::AccessNotice failed;
  failed.mode = core::AccessMode::kWifiNotSetUp;
  failed.network = "Heimnetz";
  rig.app.controller().setAccessNotice(failed);
  rig.runUntil(2500);
  checkPanel(rig.display, "sim_wifi_failed");

  // Closed again: the briefing as before.
  rig.app.controller().setAccessNotice({});
  rig.runUntil(3000);
  TEST_ASSERT_TRUE(rig.app.controller().state().notice.mode == core::AccessMode::kNone);
}

// A wrong calendar address (the server sends a sign-in page instead of the
// iCal file): shown at once in the column and in the sentence, without the
// minute of "Wird geladen …" and "Abruf fehlgeschlagen".
void test_calendar_address_wrong() {
  Rig rig(kBriefingConfig, "calendar_address", true, kBriefingMorning);
  rig.weather.fixture = "muenchen_20261022.json";
  rig.calendar.fixture = "not_ical.html";
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, rig.calendar.requests);
  checkPanel(rig.display, "sim_calendar_address");
}

// The morning of the briefing with other widgets in the columns.
void checkLayout(const char* slots, const char* name) {
  std::string config = kBriefingConfig;
  config.replace(config.find('{'), 1, std::string(R"({"layout": {"slots": )") + slots + "},");
  Rig rig(config.c_str(), "briefing", true, kBriefingMorning);
  rig.weather.fixture = "muenchen_20261022.json";
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  checkPanel(rig.display, name);
}

void test_briefing_layouts() {
  // Band + 3: the wide column follows the departures (step M).
  checkLayout(R"(["calendar", "mvg", "weather"])", "sim_layout_wide_middle");
  checkLayout(R"(["weather", "calendar", "mvg"])", "sim_layout_wide_right");
  // Without a widget that needs M the first column is the wide one: the
  // calendar and the weather at step M.
  checkLayout(R"(["calendar", "weather", "weather"])", "sim_layout_calendar_m");
  checkLayout(R"(["weather", "calendar", "calendar"])", "sim_layout_weather_m");
  // Band + 2: every widget at step L.
  checkLayout(R"(["mvg", "weather"])", "sim_layout_two_mvg_weather");
  checkLayout(R"(["calendar", "mvg"])", "sim_layout_two_calendar_mvg");
}

void test_band_plus_two_refreshes_its_halves() {
  std::string config = kBriefingConfig;
  config.replace(config.find('{'), 1, R"({"layout": {"slots": ["weather", "mvg"]},)");
  Rig rig(config.c_str(), "briefing", true, kBriefingMorning);
  rig.weather.fixture = "muenchen_20261022.json";
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  // 07:42:01: the clock changes, the weather (left half) does not. The
  // refresh areas of the columns are the halves of the screen.
  rig.runUntil(11000);
  const hal::PngDisplay::Update& u = rig.display.updates().back();
  TEST_ASSERT_TRUE(u.mode == hal::Refresh::kPartial);
  TEST_ASSERT_TRUE(contains(u.regions, 0, 0));
  TEST_ASSERT_FALSE(contains(u.regions, 0, 205));
  const std::vector<hal::Rect> areas = rig.app.screen().areas();
  TEST_ASSERT_TRUE(contains(areas, 0, 205));
  TEST_ASSERT_TRUE(contains(areas, 400, 205));
  TEST_ASSERT_FALSE(contains(areas, 313, 205));
  TEST_ASSERT_FALSE(contains(areas, 553, 205));
}

// The band switch of the weather ("widgets.weather.band").
void test_band_switch_of_the_weather() {
  // Off and in a column: the column and the picture stay, the sentence
  // leaves out the weather.
  const std::string name = R"("name": "München")";
  const std::string off = R"("name": "München", "band": false)";
  std::string config = kBriefingConfig;
  config.replace(config.find(name), name.size(), off);
  Rig rig(config.c_str(), "band_off", true, kBriefingMorning);
  rig.weather.fixture = "muenchen_20261022.json";
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, rig.weather.requests);
  checkPanel(rig.display, "sim_band_weather_sentence_off");

  // Off and in no column: the switch is about the sentence only; the
  // weather is still fetched for the picture and the temperature.
  std::string two = kBriefingConfig;
  two.replace(two.find('{'), 1, R"({"layout": {"slots": ["mvg", "calendar"]},)");
  const std::string two_on = two;
  two.replace(two.find(name), name.size(), off);
  Rig alone(two.c_str(), "band_off_alone", true, kBriefingMorning);
  alone.weather.fixture = "muenchen_20261022.json";
  TEST_ASSERT_EQUAL_size_t(0, alone.issues.size());
  alone.app.controller().setNetworkConnected(true);
  alone.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, alone.weather.requests);
  checkPanel(alone.display, "sim_band_weather_off_alone");

  // On (the default) and in no column: fetched for the band, as before.
  Rig fetched(two_on.c_str(), "band_on_alone", true, kBriefingMorning);
  fetched.weather.fixture = "muenchen_20261022.json";
  fetched.app.controller().setNetworkConnected(true);
  fetched.runUntil(0);
  TEST_ASSERT_EQUAL_INT(1, fetched.weather.requests);
}

// A jam of the route widget in the band, only in its time window and with
// the band switch on.
std::string routeConfig(const char* route_extra) {
  return std::string(R"({"language": "de", "layout": {"slots": ["route", "calendar", "weather"]},
    "widgets": {"weather": {"latitude": 48.137, "longitude": 11.575, "name": "München"},
    "route": {"from": {"latitude": 48.10, "longitude": 11.50},
              "to": {"latitude": 48.29, "longitude": 11.576}, )") +
         route_extra + "}}}";
}

std::vector<uint8_t> bandRows(const hal::PngDisplay& display) {
  const std::vector<uint8_t>& panel = display.panel();
  return std::vector<uint8_t>(panel.begin(), panel.begin() + 205 * display.stride());
}

void test_route_jam_in_band() {
  // Friday morning, in the default window (Monday to Friday 6:00-9:30).
  const std::string in_window = routeConfig(R"("alternatives": 0)");
  Rig rig(in_window.c_str(), "route_band", true, kReadmeMorning);
  useReadmeData(rig);
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(30000);
  TEST_ASSERT_TRUE(rig.route.requests >= 1);
  checkPanel(rig.display, "sim_route_band");

  const std::string off = routeConfig(R"("alternatives": 0, "band": false)");
  Rig switched(off.c_str(), "route_band_off", true, kReadmeMorning);
  useReadmeData(switched);
  TEST_ASSERT_EQUAL_size_t(0, switched.issues.size());
  switched.app.controller().setNetworkConnected(true);
  switched.runUntil(30000);

  // Outside the window (weekends only): the start fetches anyway, but the
  // band says nothing about it.
  const std::string weekend = routeConfig(
      R"("alternatives": 0, "window": {"days": "sat-sun", "from": "06:00", "to": "09:30"})");
  Rig outside(weekend.c_str(), "route_band_outside", true, kReadmeMorning);
  useReadmeData(outside);
  outside.app.controller().setNetworkConnected(true);
  outside.runUntil(30000);
  TEST_ASSERT_TRUE(outside.route.requests >= 1);

  TEST_ASSERT_TRUE(bandRows(switched.display) == bandRows(outside.display));
  TEST_ASSERT_FALSE(bandRows(rig.display) == bandRows(outside.display));
}

void test_band_switch_is_checked() {
  // Not a switch: reported by the reader of the key. Every widget has a
  // switch now (the calendar since 2026-11-16).
  Rig bad(R"({"widgets": {"mvg": {"band": "yes"}}})", "band_bad");
  bool wrong_type = false;
  for (const auto& i : bad.issues) wrong_type = wrong_type || i.path == "widgets.mvg.band";
  TEST_ASSERT_TRUE(wrong_type);
  Rig calendar(R"({"widgets": {"calendar": {"band": false}}})", "band_calendar");
  TEST_ASSERT_EQUAL_size_t(0, calendar.issues.size());
}

void test_band_switch_defaults() {
  // Without "band" in the file the calendar stays out of the band (since
  // 1.1.0), the others are in; a stored value wins.
  const auto enabled = [](const char* json, const char* id) {
    JsonDocument doc;
    deserializeJson(doc, json);
    core::ConfigIssues issues;
    const bool on =
        widgets::bandEnabled(doc.as<JsonObjectConst>(), *widgets::findWidgetType(id), issues);
    TEST_ASSERT_EQUAL_size_t(0, issues.size());
    return on;
  };
  TEST_ASSERT_FALSE(enabled("{}", "calendar"));
  TEST_ASSERT_FALSE(enabled(R"({"widgets": {"calendar": {"days": 3}}})", "calendar"));
  TEST_ASSERT_TRUE(enabled(R"({"widgets": {"calendar": {"band": true}}})", "calendar"));
  TEST_ASSERT_TRUE(enabled("{}", "mvg"));
  TEST_ASSERT_FALSE(enabled(R"({"widgets": {"mvg": {"band": false}}})", "mvg"));
}

void test_removed_grid_setting_is_reported() {
  // "layout.grid" from older files: a message, the display as usual.
  std::string config = kBriefingConfig;
  config.replace(config.find('{'), 1, R"({"layout": {"grid": "equal"},)");
  Rig rig(config.c_str(), "briefing", true, kReadmeMorning);
  useReadmeData(rig);
  TEST_ASSERT_EQUAL_size_t(1, rig.issues.size());
  TEST_ASSERT_EQUAL_STRING("layout.grid", rig.issues[0].path.c_str());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  checkPanel(rig.display, "sim_briefing_morning");
}

void test_briefing_morning_in_english() {
  // The same morning in English (for the README). Only the language, the
  // names of the directions and of the place and the calendar (the same week
  // with English titles) differ; disruption texts stay German, as MVG sends
  // them only in German.
  std::string config = kBriefingConfig;
  config.replace(config.find(R"("language": "de")"), 16, R"("language": "en")");
  config.replace(config.find("Zentrum"), std::strlen("Zentrum"), "Centre");
  config.replace(config.find("Auswärts"), std::strlen("Auswärts"), "Outbound");
  config.replace(config.find("München"), std::strlen("München"), "Munich");
  Rig rig(config.c_str(), "briefing", true, kReadmeMorning);
  useReadmeData(rig, "readme_en.ics");
  TEST_ASSERT_EQUAL_size_t(0, rig.issues.size());
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(0);
  checkPanel(rig.display, "sim_briefing_morning_en");
}

void test_briefing_not_set_up() {
  // Without station, calendar address and location: messages in the
  // columns, the band only greets.
  Rig rig(R"({"language": "en"})", "briefing_setup", false, kBriefingMorning);
  rig.app.controller().setNetworkConnected(true);
  rig.runUntil(2000);
  checkPanel(rig.display, "sim_briefing_not_set_up");
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_normal_operation_and_refresh_types);
  RUN_TEST(test_short_outage_is_bridged_then_age_is_shown);
  RUN_TEST(test_mvg_fetch_is_spread_over_the_minute);
  RUN_TEST(test_no_connection_from_the_start);
  RUN_TEST(test_update_failed);
  RUN_TEST(test_start_screen);
  RUN_TEST(test_station_name_from_the_api);
  RUN_TEST(test_station_name_after_a_failure);
  RUN_TEST(test_missing_settings_and_unknown_widget);
  RUN_TEST(test_widget_in_a_column_it_does_not_fit);
  RUN_TEST(test_layout_follows_the_widgets);
  RUN_TEST(test_wide_column_from_the_configuration);
  RUN_TEST(test_settings_page_gets_the_layouts);
  RUN_TEST(test_one_source_for_several_views);
  RUN_TEST(test_briefing_morning);
  RUN_TEST(test_briefing_morning_in_english);
  RUN_TEST(test_access_notices);
  RUN_TEST(test_calendar_address_wrong);
  RUN_TEST(test_briefing_layouts);
  RUN_TEST(test_band_plus_two_refreshes_its_halves);
  RUN_TEST(test_band_switch_of_the_weather);
  RUN_TEST(test_band_switch_is_checked);
  RUN_TEST(test_band_switch_defaults);
  RUN_TEST(test_route_jam_in_band);
  RUN_TEST(test_removed_grid_setting_is_reported);
  RUN_TEST(test_briefing_not_set_up);
  return UNITY_END();
}
