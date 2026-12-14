// Tests of the route widget (widgets/route; setup
// help of the settings page):
// configuration, URL, building the trip from a TomTom answer (order, jams,
// names, duplicates, stable names), errors and the column view with
// reference images (update with INKTAVLA_UPDATE_PREVIEWS=1).
//
// The answers are invented here (shape and fields of TomTom's
// calculateRoute, made-up places and roads); real answers are never stored
// (TomTom terms, clause 11.4).

#include <unity.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/reference_image.h"
#include "core/config.h"
#include "core/time.h"
#include "hal/png.h"
#include "ui/bitmap.h"
#include "ui/layout.h"
#include "widgets/registry.h"
#include "widgets/route/api.h"
#include "widgets/route/column_view.h"
#include "widgets/route/config.h"
#include "widgets/route/setup.h"
#include "widgets/route/trip.h"
#include "widgets/route/widget.h"

namespace route = widgets::route;

namespace {

// Tuesday 2026-12-01 07:45 CET.
constexpr int64_t kMorning = 1796107500;
// Tuesday 2026-12-01 20:00 CET (outside the default window).
constexpr int64_t kEvening = 1796151600;

// --- Invented answers ----------------------------------------------------------

struct Section {
  const char* type;  // "TRAFFIC" or "IMPORTANT_ROAD_STRETCH"
  double from, to;   // share of the points (0..1)
  const char* category = "";
  int magnitude = 0;
  int delay_s = 0;
  const char* number = nullptr;  // road number, e.g. "A7"
  const char* street = nullptr;
};

struct Fake {
  std::vector<std::pair<double, double>> corners;  // km east, km north of the start
  int travel_s = 0;
  int delay_s = 0;
  int no_traffic_s = 0;
  std::vector<Section> sections;
};

constexpr double kLat0 = 50.0;
constexpr double kLon0 = 10.0;

// A point about every 200 m along the corners.
std::vector<std::pair<double, double>> densify(const std::vector<std::pair<double, double>>& c) {
  std::vector<std::pair<double, double>> out;
  for (size_t i = 1; i < c.size(); i++) {
    const double len = std::hypot(c[i].first - c[i - 1].first, c[i].second - c[i - 1].second);
    const int steps = std::max(1, static_cast<int>(len / 0.2));
    for (int s = 0; s < steps; s++) {
      const double t = static_cast<double>(s) / steps;
      out.push_back({c[i - 1].first + t * (c[i].first - c[i - 1].first),
                     c[i - 1].second + t * (c[i].second - c[i - 1].second)});
    }
  }
  out.push_back(c.back());
  return out;
}

void addRoute(JsonArray routes, const Fake& fake) {
  JsonObject r = routes.add<JsonObject>();
  const auto points = densify(fake.corners);
  double length = 0;
  for (size_t i = 1; i < points.size(); i++) {
    length +=
        std::hypot(points[i].first - points[i - 1].first, points[i].second - points[i - 1].second);
  }
  JsonObject summary = r["summary"].to<JsonObject>();
  summary["lengthInMeters"] = static_cast<int>(length * 1000);
  summary["travelTimeInSeconds"] = fake.travel_s;
  summary["trafficDelayInSeconds"] = fake.delay_s;
  summary["noTrafficTravelTimeInSeconds"] = fake.no_traffic_s;
  JsonArray pts = r["legs"][0]["points"].to<JsonArray>();
  for (const auto& p : points) {
    JsonObject o = pts.add<JsonObject>();
    o["latitude"] = kLat0 + p.second / 111.195;
    o["longitude"] = kLon0 + p.first / (111.195 * std::cos(kLat0 * 3.14159265358979 / 180));
  }
  JsonArray sections = r["sections"].to<JsonArray>();
  const int last = static_cast<int>(points.size()) - 1;
  for (const Section& s : fake.sections) {
    JsonObject o = sections.add<JsonObject>();
    o["startPointIndex"] = static_cast<int>(s.from * last);
    o["endPointIndex"] = static_cast<int>(s.to * last);
    o["sectionType"] = s.type;
    if (std::string(s.type) == "TRAFFIC") {
      o["simpleCategory"] = s.category;
      o["magnitudeOfDelay"] = s.magnitude;
      o["delayInSeconds"] = s.delay_s;
    } else {
      if (s.number != nullptr) {
        JsonArray numbers = o["roadNumbers"].to<JsonArray>();
        numbers.add<JsonObject>()["text"] = "E99";
        numbers.add<JsonObject>()["text"] = s.number;
      }
      if (s.street != nullptr) o["streetName"]["text"] = s.street;
    }
  }
}

// TomTom's suggestion over the north (A7, 41 min with 6 min of jams), an
// alternative in the south (B19, 47 min) and one in the middle that is a
// minute faster than the suggestion (St2290, 40 min).
Fake northA7() {
  return {{{0, 0}, {3, 4}, {10, 6}, {17, 4}, {20, 0}},
          41 * 60,
          390,
          26 * 60,
          {{"IMPORTANT_ROAD_STRETCH", 0.1, 0.9, "", 0, 0, "A7"},
           {"TRAFFIC", 0.2, 0.25, "ROAD_WORK", 4, 0},
           {"TRAFFIC", 0.4, 0.5, "JAM", 2, 300},
           {"TRAFFIC", 0.6, 0.66, "JAM", 1, 150},
           {"TRAFFIC", 0.7, 0.72, "JAM", 1, 60},
           {"TRAFFIC", 0.8, 0.82, "OTHER", 4, 0}}};
}

Fake southB19() {
  return {{{0, 0}, {4, -5}, {12, -6}, {20, 0}},
          47 * 60,
          600,
          30 * 60,
          {{"IMPORTANT_ROAD_STRETCH", 0.05, 0.95, "", 0, 0, "B19"},
           {"TRAFFIC", 0.5, 0.6, "JAM", 2, 600}}};
}

Fake middleSt2290() {
  return {{{0, 0}, {6, 1.5}, {14, -1.5}, {20, 0}},
          40 * 60,
          0,
          29 * 60,
          {{"IMPORTANT_ROAD_STRETCH", 0.1, 0.6, "", 0, 0, "St2290"},
           {"IMPORTANT_ROAD_STRETCH", 0.6, 0.9, "", 0, 0, nullptr, "Hauptstraße"}}};
}

JsonDocument answer(const std::vector<Fake>& fakes) {
  JsonDocument doc;
  JsonArray routes = doc["routes"].to<JsonArray>();
  for (const Fake& f : fakes) addRoute(routes, f);
  return doc;
}

route::Trip build(const std::vector<Fake>& fakes, int alternatives = 2,
                  const route::Trip& previous = {}) {
  JsonDocument doc = answer(fakes);
  route::Trip trip;
  TEST_ASSERT_TRUE(
      route::buildTrip(doc.as<JsonObjectConst>(), alternatives, previous, kMorning, trip));
  return trip;
}

// --- Fake API -------------------------------------------------------------------

class FakeApi : public route::Source {
 public:
  bool configured() const override { return key; }
  // Without traffic like TomTom with traffic=false and maxAlternatives=0:
  // only the first route, on free roads.
  bool fetchRoutes(const route::Config& config, bool traffic, JsonDocument& doc) override {
    (void)config;
    requests.push_back(traffic);
    if (status != 200) {
      error = route::errorForStatus(status);
      return false;
    }
    if (traffic) {
      doc = answer(fakes);
      return true;
    }
    Fake free_road = fakes[0];
    free_road.travel_s = free_road.no_traffic_s;
    free_road.delay_s = 0;
    free_road.sections.erase(
        std::remove_if(free_road.sections.begin(), free_road.sections.end(),
                       [](const Section& x) { return std::string(x.type) == "TRAFFIC"; }),
        free_road.sections.end());
    doc = answer({free_road});
    return true;
  }
  route::FetchError lastError() const override { return error; }

  bool key = true;
  int status = 200;
  std::vector<Fake> fakes = {northA7(), southB19(), middleSt2290()};
  route::FetchError error = route::FetchError::kNone;
  std::vector<bool> requests;  // traffic of each request
};

route::Config placesSet() {
  route::Config c;
  c.from = {"Zuhause", kLat0, kLon0, true};
  c.to = {"Arbeit", kLat0, kLon0 + 0.28, true};
  c.north_up = false;  // turned map; north up has its own test
  return c;
}

core::ConfigIssues parse(const char* json, route::Config& out) {
  JsonDocument doc;
  deserializeJson(doc, json);
  core::ConfigIssues issues;
  out = route::parseConfig(doc.as<JsonObjectConst>(), issues);
  return issues;
}

// --- Reference images ---------------------------------------------------------

void check(const ui::Bitmap& bitmap, const char* name) {
  test_support::checkPng(
      hal::png::encode(bitmap.data(), bitmap.width(), bitmap.height(), bitmap.stride()), name);
}

// Columns of the steps M and L side by side (gap 26 px like the screen).
void drawColumns(route::RouteSource& source, int64_t now, ui::Language language, const char* name,
                 const char* note = "", bool alert = false) {
  const int m = ui::stepWidth(ui::SizeStep::kM), l = ui::stepWidth(ui::SizeStep::kL);
  ui::Bitmap bitmap(m + 26 + l, 260);
  widgets::DrawContext context;
  context.now_s = now;
  context.language = language;
  context.note = note;
  context.note_alert = alert;
  {
    ui::BitmapCanvas canvas(bitmap, 0, 0, m, 260);
    route::RouteColumnView(source, ui::SizeStep::kM).draw(canvas, context);
  }
  {
    ui::BitmapCanvas canvas(bitmap, m + 26, 0, l, 260);
    route::RouteColumnView(source, ui::SizeStep::kL).draw(canvas, context);
  }
  check(bitmap, name);
}

}  // namespace

void setUp() { core::setTimeZone(core::kDefaultTimeZone); }
void tearDown() { test_support::ignoreIfReferencesWritten(); }

// --- Configuration ---------------------------------------------------------------

void test_config_defaults() {
  route::Config c;
  TEST_ASSERT_TRUE(parse("{}", c).empty());
  TEST_ASSERT_FALSE(c.from.set);
  TEST_ASSERT_EQUAL(2, c.alternatives);
  TEST_ASSERT_EQUAL_HEX8(0x3E, c.window.days);
  TEST_ASSERT_EQUAL(360, c.window.from_min);
  TEST_ASSERT_EQUAL(570, c.window.to_min);
  TEST_ASSERT_TRUE(c.north_up);
  TEST_ASSERT_EQUAL_UINT32(120, route::intervalSeconds(c.window));
}

void test_config_full() {
  route::Config c;
  const auto issues = parse(
      R"({"from":{"name":"Zuhause","latitude":48.1,"longitude":11.5},
          "to":{"name":"Arbeit","latitude":48.2,"longitude":11.6},"title":"Büro",
          "alternatives":1,"window":{"days":"sat-sun","from":"08:15","to":"12:00"},
          "north_up":false})",
      c);
  TEST_ASSERT_TRUE(issues.empty());
  TEST_ASSERT_FALSE(c.north_up);
  TEST_ASSERT_TRUE(c.from.set && c.to.set);
  TEST_ASSERT_EQUAL_STRING("Arbeit", c.to.name.c_str());
  TEST_ASSERT_EQUAL_STRING("Büro", c.title.c_str());
  TEST_ASSERT_EQUAL(1, c.alternatives);
  TEST_ASSERT_EQUAL_HEX8(0x41, c.window.days);
  TEST_ASSERT_EQUAL(495, c.window.from_min);
  TEST_ASSERT_EQUAL(720, c.window.to_min);
}

void test_config_always_and_long_windows_every_3_minutes() {
  route::Config c;
  TEST_ASSERT_TRUE(parse(R"({"window":"always"})", c).empty());
  TEST_ASSERT_TRUE(c.window.always());
  TEST_ASSERT_EQUAL_UINT32(180, route::intervalSeconds(c.window));
  TEST_ASSERT_TRUE(parse(R"({"window":{"days":"daily","from":"00:00","to":"24:00"}})", c).empty());
  TEST_ASSERT_TRUE(c.window.always());
  TEST_ASSERT_TRUE(parse(R"({"window":{"from":"03:00","to":"23:30"}})", c).empty());
  TEST_ASSERT_EQUAL_UINT32(180, route::intervalSeconds(c.window));
  TEST_ASSERT_TRUE(parse(R"({"window":{"from":"05:00","to":"20:00"}})", c).empty());
  TEST_ASSERT_EQUAL_UINT32(120, route::intervalSeconds(c.window));
}

// The road of each jam and a closure on the route.
void test_jam_roads_and_closure() {
  route::Trip trip = build({northA7()});
  TEST_ASSERT_FALSE(trip.routes.empty());
  TEST_ASSERT_TRUE(trip.routes[0].jams.size() >= 1);
  for (const route::Jam& j : trip.routes[0].jams) TEST_ASSERT_EQUAL_STRING("A7", j.road.c_str());
  TEST_ASSERT_FALSE(trip.routes[0].closure);
  Fake closed = middleSt2290();
  closed.sections.push_back({"TRAFFIC", 0.7, 0.7, "ROAD_CLOSURE", 4, 0});
  trip = build({closed});
  TEST_ASSERT_TRUE(trip.routes[0].closure);
  TEST_ASSERT_EQUAL_STRING("Hauptstraße", trip.routes[0].closure_road.c_str());
  TEST_ASSERT_TRUE(trip.routes[0].jams.empty());  // no delay: not drawn
}

void test_config_errors() {
  route::Config c;
  auto issues = parse(R"({"from":{"latitude":95,"longitude":11},"alternatives":5,
                          "window":{"from":"10:00","to":"09:00"},"colour":1})",
                      c);
  TEST_ASSERT_FALSE(c.from.set);
  TEST_ASSERT_EQUAL(2, c.alternatives);
  TEST_ASSERT_EQUAL_HEX8(0x3E, c.window.days);  // default kept
  TEST_ASSERT_EQUAL(4, static_cast<int>(issues.size()));
  issues = parse(R"({"window":{"days":"weekdays"}})", c);
  TEST_ASSERT_EQUAL(1, static_cast<int>(issues.size()));
  TEST_ASSERT_EQUAL_STRING("widgets.route.window.days", issues[0].path.c_str());
}

void test_key_never_stays_in_the_file() {
  JsonDocument doc;
  deserializeJson(doc, R"({"widgets":{"route":{"key":"abc","api_key":"x","window":"always"}}})");
  TEST_ASSERT_TRUE(core::stripSecrets(doc.as<JsonObject>(), widgets::widgetSecrets()));
  TEST_ASSERT_TRUE(doc["widgets"]["route"]["key"].isNull());
  TEST_ASSERT_TRUE(doc["widgets"]["route"]["api_key"].isNull());
  TEST_ASSERT_EQUAL_STRING("always", doc["widgets"]["route"]["window"]);
}

void test_url() {
  route::Config c = placesSet();
  c.alternatives = 1;
  const std::string url = route::routeUrl(c, "k y&", true);
  TEST_ASSERT_EQUAL_STRING(
      "https://api.tomtom.com/routing/1/calculateRoute/50.00000,10.00000:50.00000,10.28000/"
      "json?key=k%20y%26&traffic=true&travelMode=car&routeType=fastest&departAt=now"
      "&routeRepresentation=polyline&computeTravelTimeFor=all&sectionType=traffic"
      "&sectionType=importantRoadStretch&maxAlternatives=1",
      url.c_str());
  // Outside the window: free roads, no alternatives.
  TEST_ASSERT_EQUAL_STRING(
      "https://api.tomtom.com/routing/1/calculateRoute/50.00000,10.00000:50.00000,10.28000/"
      "json?key=k%20y%26&traffic=false&travelMode=car&routeType=fastest&departAt=now"
      "&routeRepresentation=polyline&computeTravelTimeFor=all&sectionType=traffic"
      "&sectionType=importantRoadStretch&maxAlternatives=0",
      route::routeUrl(c, "k y&", false).c_str());
}

// --- Trip ---------------------------------------------------------------------------

void test_suggestion_first_alternatives_by_time() {
  const route::Trip trip = build({northA7(), southB19(), middleSt2290()});
  TEST_ASSERT_EQUAL(3, static_cast<int>(trip.routes.size()));
  // TomTom's suggestion stays first although the St2290 is a minute faster.
  TEST_ASSERT_EQUAL(41 * 60, trip.routes[0].travel_s);
  TEST_ASSERT_EQUAL(40 * 60, trip.routes[1].travel_s);
  TEST_ASSERT_EQUAL(47 * 60, trip.routes[2].travel_s);
  TEST_ASSERT_EQUAL(390, trip.routes[0].delay_s);
  TEST_ASSERT_EQUAL(26 * 60, trip.routes[0].no_traffic_s);
  TEST_ASSERT_EQUAL_INT64(kMorning, trip.fetched_s);
}

void test_alternatives_limit() {
  TEST_ASSERT_EQUAL(
      1, static_cast<int>(build({northA7(), southB19(), middleSt2290()}, 0).routes.size()));
  const route::Trip one = build({northA7(), southB19(), middleSt2290()}, 1);
  TEST_ASSERT_EQUAL(2, static_cast<int>(one.routes.size()));
  TEST_ASSERT_EQUAL(40 * 60, one.routes[1].travel_s);
}

void test_jams_from_two_minutes_road_works_never() {
  const route::Trip trip = build({northA7()});
  TEST_ASSERT_FALSE(trip.routes.empty());
  const auto& jams = trip.routes[0].jams;
  TEST_ASSERT_EQUAL(2, static_cast<int>(jams.size()));  // 300 s and 150 s; not 60 s, 0 s
  TEST_ASSERT_TRUE(jams[0].full);                       // JAM, magnitude 2
  TEST_ASSERT_FALSE(jams[1].full);                      // magnitude 1: hollow
  TEST_ASSERT_TRUE(jams[0].from_m < jams[0].to_m);
  TEST_ASSERT_TRUE(jams[0].to_m <= jams[1].from_m);
}

void test_shape_is_simplified() {
  const route::Trip trip = build({northA7()});
  TEST_ASSERT_FALSE(trip.routes.empty());
  const auto& shape = trip.routes[0].shape;
  TEST_ASSERT_TRUE(shape.size() >= 5);
  TEST_ASSERT_TRUE(shape.size() <= route::kMaxShapePoints);
  TEST_ASSERT_FLOAT_WITHIN(1, 0, shape.front().x);
  TEST_ASSERT_FLOAT_WITHIN(60, 20000, shape.back().x);  // ~20 km east
  TEST_ASSERT_FLOAT_WITHIN(60, 0, shape.back().y);
}

void test_names_from_the_own_part() {
  const route::Trip trip = build({northA7(), southB19(), middleSt2290()});
  TEST_ASSERT_GREATER_THAN_size_t(2, trip.routes.size());
  TEST_ASSERT_EQUAL_STRING("A7", route::routeName(trip.routes[0], ui::Language::kGerman).c_str());
  // The Hauptstraße is longer on its own part, but a number ranks first.
  TEST_ASSERT_EQUAL_STRING("St2290",
                           route::routeName(trip.routes[1], ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING("B19", route::routeName(trip.routes[2], ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL(static_cast<int>(route::Side::kNorth), static_cast<int>(trip.routes[0].side));
  TEST_ASSERT_EQUAL(static_cast<int>(route::Side::kSouth), static_cast<int>(trip.routes[2].side));
}

void test_side_when_no_road_and_equal_names() {
  // Two routes on the same road number, one north and one south.
  Fake north = northA7();
  Fake south = southB19();
  TEST_ASSERT_FALSE(south.sections.empty());
  south.sections[0].number = "A7";
  const route::Trip trip = build({north, south});
  TEST_ASSERT_GREATER_THAN_size_t(1, trip.routes.size());
  TEST_ASSERT_EQUAL_STRING("A7 Nord",
                           route::routeName(trip.routes[0], ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING("A7 South",
                           route::routeName(trip.routes[1], ui::Language::kEnglish).c_str());
  // Without important stretches only the side names the route.
  Fake plain = southB19();
  plain.sections.clear();
  const route::Trip sides = build({northA7(), plain});
  TEST_ASSERT_GREATER_THAN_size_t(1, sides.routes.size());
  TEST_ASSERT_EQUAL_STRING("Süd", route::routeName(sides.routes[1], ui::Language::kGerman).c_str());
}

void test_same_corridor_twice_is_dropped() {
  Fake copy = southB19();
  for (auto& c : copy.corners) c.second += 0.005;  // 5 m beside
  copy.travel_s += 60;
  const route::Trip trip = build({northA7(), southB19(), copy});
  TEST_ASSERT_EQUAL(2, static_cast<int>(trip.routes.size()));
  TEST_ASSERT_EQUAL(47 * 60, trip.routes[1].travel_s);
}

void test_route_keeps_its_name() {
  const route::Trip first = build({northA7(), southB19(), middleSt2290()});
  // Next update: the St2290 is gone, so the B19 alone would be named after
  // a different part; it keeps "B19" anyway. A renamed previous trip shows it.
  route::Trip previous = first;
  TEST_ASSERT_GREATER_THAN_size_t(2, previous.routes.size());
  previous.routes[2].road = "B19 alt";
  const route::Trip next = build({northA7(), southB19()}, 2, previous);
  TEST_ASSERT_GREATER_THAN_size_t(1, next.routes.size());
  TEST_ASSERT_EQUAL_STRING("B19 alt", next.routes[1].road.c_str());
  // Not if another route has that name now.
  previous.routes[2].road = "A7";
  const route::Trip clash = build({northA7(), southB19()}, 2, previous);
  TEST_ASSERT_GREATER_THAN_size_t(1, clash.routes.size());
  TEST_ASSERT_EQUAL_STRING("B19", clash.routes[1].road.c_str());
}

void test_answer_without_route() {
  JsonDocument doc;
  doc["routes"].to<JsonArray>();
  route::Trip trip;
  TEST_ASSERT_FALSE(route::buildTrip(doc.as<JsonObjectConst>(), 2, {}, kMorning, trip));
}

// --- Source ------------------------------------------------------------------------------

// The fetch (up to ~10 s) lies in seconds 46-59 for every spread, also
// at the opening of the window, so it never meets the departures (seconds
// 20-45; Befund 2026-12-05).
void test_source_fetches_in_seconds_46_to_59() {
  FakeApi api;
  route::Config always = placesSet();
  always.window.days = 0x7F;
  always.window.from_min = 0;
  always.window.to_min = 1440;
  for (const route::Config& config : {placesSet(), always}) {
    route::RouteSource source(config, api);
    const core::Schedule base = source.schedule();
    TEST_ASSERT_EQUAL_INT32(46, base.offset_s);
    TEST_ASSERT_EQUAL_UINT32(13, base.spread_s);
    for (uint32_t r = 0; r <= base.spread_s; r++) {
      core::Schedule s = base;
      s.offset_s += static_cast<int32_t>(r);
      core::Scheduler scheduler;
      const core::Scheduler::TaskId id = scheduler.add(s);
      for (const int64_t wall : {kMorning, kMorning + 77, kEvening}) {
        scheduler.markSuccess(id, 0, wall);
        const int64_t slot = wall + scheduler.msUntilNextDue(0) / 1000;
        TEST_ASSERT_TRUE(slot > wall);
        TEST_ASSERT_EQUAL_INT64(46 + r, slot % 60);
      }
    }
  }
}

// Once more right after the window (Tuesday 9:30) and then not before
// it opens again (Wednesday 6:00); in the window with traffic, outside on
// free roads with only TomTom's route.
void test_source_fetches_without_traffic_after_window() {
  constexpr int64_t kTue929 = 1796113740;  // Tuesday 2026-12-01 09:29 CET
  constexpr int64_t kWed600 = 1796187600;  // Wednesday 06:00 CET
  FakeApi api;
  route::RouteSource source(placesSet(), api);
  core::Scheduler scheduler;
  const core::Scheduler::TaskId id = scheduler.add(source.schedule());
  scheduler.markSuccess(id, 0, kTue929 + 50);
  const int64_t after = kTue929 + 50 + scheduler.msUntilNextDue(0) / 1000;
  TEST_ASSERT_TRUE(after >= kTue929 + 60 && after < kTue929 + 60 + 120);
  TEST_ASSERT_FALSE(core::inWindow(source.config().window, after));
  scheduler.markSuccess(id, 0, after);
  TEST_ASSERT_EQUAL_INT64(kWed600 + 46, after + scheduler.msUntilNextDue(0) / 1000);

  TEST_ASSERT_TRUE(source.fetch(kMorning));
  TEST_ASSERT_EQUAL(3, static_cast<int>(source.trip().routes.size()));
  TEST_ASSERT_TRUE(source.fetch(after));
  TEST_ASSERT_EQUAL(2, static_cast<int>(api.requests.size()));
  TEST_ASSERT_TRUE(api.requests[0]);
  TEST_ASSERT_FALSE(api.requests[1]);
  TEST_ASSERT_EQUAL(1, static_cast<int>(source.trip().routes.size()));
  TEST_ASSERT_EQUAL(0, source.trip().routes[0].delay_s);
  TEST_ASSERT_TRUE(source.trip().routes[0].jams.empty());

  // "Always": every request with traffic.
  route::Config always = placesSet();
  always.window = core::TimeWindow{};
  FakeApi api2;
  route::RouteSource all_day(always, api2);
  all_day.fetch(kEvening);
  TEST_ASSERT_TRUE(api2.requests.at(0));
}

void test_source_schedule_setup_and_errors() {
  FakeApi api;
  route::RouteSource source(placesSet(), api);
  const core::Schedule s = source.schedule();
  TEST_ASSERT_EQUAL_UINT32(120, s.interval_s);
  TEST_ASSERT_EQUAL_HEX8(0x3E, s.window.days);
  TEST_ASSERT_TRUE(source.isSetUp());
  TEST_ASSERT_TRUE(source.fetch(kMorning));
  TEST_ASSERT_EQUAL(3, static_cast<int>(source.trip().routes.size()));

  api.status = 403;
  TEST_ASSERT_FALSE(source.fetch(kMorning));
  TEST_ASSERT_EQUAL(3, static_cast<int>(source.trip().routes.size()));  // old data kept
  widgets::Problem p = source.problem(ui::Language::kGerman);
  TEST_ASSERT_EQUAL_STRING("TomTom-Schlüssel prüfen", p.message.c_str());
  TEST_ASSERT_TRUE(p.settings);
  api.status = 429;
  source.fetch(kMorning);
  TEST_ASSERT_EQUAL_STRING("TomTom-Kontingent aufgebraucht",
                           source.problem(ui::Language::kGerman).message.c_str());
  api.status = 500;
  source.fetch(kMorning);
  TEST_ASSERT_TRUE(source.problem(ui::Language::kGerman).message.empty());

  api.key = false;
  TEST_ASSERT_FALSE(source.isSetUp());
  TEST_ASSERT_EQUAL_STRING("TomTom-Schlüssel fehlt",
                           source.setupMessage(ui::Language::kGerman).message.c_str());
  FakeApi keyed;
  route::RouteSource no_places(route::Config{}, keyed);
  TEST_ASSERT_FALSE(no_places.isSetUp());
  TEST_ASSERT_EQUAL_STRING("Start und Ziel fehlen",
                           no_places.setupMessage(ui::Language::kGerman).message.c_str());
}

void test_jam_text() {
  TEST_ASSERT_EQUAL_STRING("Stau: 6min", route::jamText(360, ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING("Jam: 99min", route::jamText(7200, ui::Language::kEnglish).c_str());
}

// --- Reference images -------------------------------------------------------------------

// Rounded map line: the ends stay, every pass
// doubles the points, a jam still finds its part on the rounded line.
void test_map_line_is_smoothed() {
  const std::vector<route::MapPoint> line = {
      {{10, 50}, 0}, {{60, 50}, 1000}, {{60, 10}, 1800}, {{120, 10}, 3000}};
  const std::vector<route::MapPoint> s = route::smoothLine(line);
  TEST_ASSERT_EQUAL_size_t(line.size() * 8, s.size());
  TEST_ASSERT_EQUAL_FLOAT(10, s.front().p.x);
  TEST_ASSERT_EQUAL_FLOAT(50, s.front().p.y);
  TEST_ASSERT_EQUAL_FLOAT(0, s.front().along_m);
  TEST_ASSERT_EQUAL_FLOAT(120, s.back().p.x);
  TEST_ASSERT_EQUAL_FLOAT(10, s.back().p.y);
  TEST_ASSERT_EQUAL_FLOAT(3000, s.back().along_m);
  for (size_t i = 1; i < s.size(); i++) TEST_ASSERT_TRUE(s[i].along_m >= s[i - 1].along_m);
  // The corner at (60, 50) is cut: no point of the rounded line lies on it.
  for (const route::MapPoint& m : s) TEST_ASSERT_FALSE(m.p.x == 60 && m.p.y == 50);
  // A jam around the corner and a short one between two rounded points.
  const std::vector<ui::PointF> jam = route::linePart(s, 800, 1400);
  TEST_ASSERT_TRUE(jam.size() >= 3);
  TEST_ASSERT_TRUE(route::linePart(s, 2500, 2501).size() >= 2);
  TEST_ASSERT_EQUAL(0, static_cast<int>(route::linePart(s, 3100, 3200).size()));
  // Two points stay a straight line.
  TEST_ASSERT_EQUAL_size_t(2, route::smoothLine({line[0], line[1]}).size());
}

// Distance from a point to a line on the screen.
double clearance(const ui::PointF& p, const std::vector<ui::PointF>& line) {
  double best = 1e9;
  for (size_t i = 1; i < line.size(); i++) {
    const double dx = line[i].x - line[i - 1].x, dy = line[i].y - line[i - 1].y;
    const double t = std::clamp(
        ((p.x - line[i - 1].x) * dx + (p.y - line[i - 1].y) * dy) / (dx * dx + dy * dy), 0.0, 1.0);
    best = std::min(best, std::hypot(p.x - line[i - 1].x - t * dx, p.y - line[i - 1].y - t * dy));
  }
  return best;
}

// Two alternatives that share their first part (mirrored: their last part):
// no number may sit on the shared part or where the two split.
void test_marks_keep_clear_of_the_other_routes() {
  for (const bool mirrored : {false, true}) {
    auto line = [mirrored](std::vector<ui::PointF> points) {
      if (mirrored) {
        for (ui::PointF& p : points) p.x = 300 - p.x;
        std::reverse(points.begin(), points.end());
      }
      return points;
    };
    const auto main = line({{20, 40}, {280, 40}});
    const auto back = line({{20, 40}, {60, 100}, {140, 100}, {170, 40}, {280, 40}});
    const auto far = line({{20, 40}, {60, 100}, {140, 100}, {200, 130}, {240, 100}, {280, 40}});
    for (const auto& alternatives : {std::vector{back, far}, std::vector{far, back}}) {
      const auto marks = route::markPoints(main, alternatives, 0, 0, 300, 150);
      for (size_t n = 0; n < alternatives.size(); n++) {
        TEST_ASSERT_TRUE(marks[n].has_value());
        TEST_ASSERT_TRUE(clearance(*marks[n], alternatives[n]) < 1);
        TEST_ASSERT_TRUE(clearance(*marks[n], alternatives[1 - n]) > 9);
        TEST_ASSERT_TRUE(clearance(*marks[n], main) > 9);
      }
    }
  }
}

void test_view_morning() {
  FakeApi api;
  route::RouteSource source(placesSet(), api);
  source.fetch(kMorning);
  drawColumns(source, kMorning + 60, ui::Language::kGerman, "route_columns");
}

void test_view_free_road_one_alternative_long_name_english() {
  FakeApi api;
  Fake free_road = northA7();
  free_road.delay_s = 0;
  free_road.sections = {
      {"IMPORTANT_ROAD_STRETCH", 0.1, 0.9, "", 0, 0, nullptr, "Mittlerer-Ring-Tangente"}};
  api.fakes = {free_road, southB19()};
  route::Config c = placesSet();
  c.window = core::TimeWindow{};
  route::RouteSource source(c, api);
  source.fetch(kMorning);
  drawColumns(source, kMorning + 60, ui::Language::kEnglish, "route_columns_free_en");
}

// Column title: the own name of the goal, else "Arbeit" / "Work".
void test_view_title() {
  FakeApi api;
  route::Config c = placesSet();
  route::RouteSource source(c, api);
  route::RouteColumnView view(source, ui::SizeStep::kM);
  TEST_ASSERT_EQUAL_STRING("Arbeit", view.title(ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING("Work", view.title(ui::Language::kEnglish).c_str());
  c.title = "Büro Nord";
  route::RouteSource own(c, api);
  TEST_ASSERT_EQUAL_STRING(
      "Büro Nord",
      route::RouteColumnView(own, ui::SizeStep::kM).title(ui::Language::kEnglish).c_str());
}

// "North up": the map is not turned (the default routes lead north-east),
// with an own title.
void test_view_north_up() {
  FakeApi api;
  route::Config c = placesSet();
  c.north_up = true;  // the default
  c.title = "Büro Nord";
  route::RouteSource source(c, api);
  source.fetch(kMorning);
  drawColumns(source, kMorning + 60, ui::Language::kGerman, "route_columns_north_up");
}

void test_view_without_alternatives_and_stale() {
  FakeApi api;
  route::Config c = placesSet();
  c.alternatives = 0;
  route::RouteSource source(c, api);
  source.fetch(kMorning);
  drawColumns(source, kMorning + 600, ui::Language::kGerman, "route_columns_single", "Stand 7:45",
              true);
}

// Outside the window: TomTom's fastest route on free roads (fetched after
// the window), "Nächste Abfrage:" and the opening centred at the bottom.
void test_view_outside_window() {
  FakeApi api;
  api.fakes = {southB19(), northA7()};  // the suggestion with traffic is not drawn
  route::RouteSource source(placesSet(), api);
  source.fetch(kMorning);
  api.fakes = {northA7(), southB19()};
  source.fetch(kEvening - 600);
  drawColumns(source, kEvening, ui::Language::kGerman, "route_columns_evening");
  drawColumns(source, kEvening, ui::Language::kEnglish, "route_columns_evening_en");
}

// Window opens at 6:00 with the data of an earlier day (last update 9:28):
// neither column nor band may show it as the traffic of now.
void test_old_trip_is_not_current() {
  constexpr int64_t kToday6 = 1796101200;        // Tuesday 2026-12-01 06:00 CET
  constexpr int64_t kYesterday928 = 1796027280;  // Monday 09:28
  constexpr int64_t kFriday928 = 1795768080;     // Friday 2026-11-27 09:28
  FakeApi api;
  route::RouteSource source(placesSet(), api);
  const core::TimeWindow& window = source.config().window;
  widgets::BandContext context;
  context.language = ui::Language::kGerman;
  for (int64_t fetched : {kYesterday928, kFriday928}) {
    source.fetch(fetched);
    context.now_s = fetched;
    TEST_ASSERT_TRUE(route::tripIsCurrent(source.trip(), window, context.now_s));
    TEST_ASSERT_FALSE(source.bandPart(context).text.empty());
    context.now_s = kToday6;
    TEST_ASSERT_FALSE(route::tripIsCurrent(source.trip(), window, context.now_s));
    TEST_ASSERT_TRUE(source.bandPart(context).text.empty());
  }
  // Today's data stays current during an outage (the title shows its age).
  source.fetch(kToday6 + 50);
  TEST_ASSERT_TRUE(route::tripIsCurrent(source.trip(), window, kToday6 + 3600));
  // "always": still current right after midnight.
  source.fetch(kToday6 - 6 * 3600 - 60);
  TEST_ASSERT_TRUE(
      route::tripIsCurrent(source.trip(), core::TimeWindow{}, kToday6 - 6 * 3600 + 60));
}

void test_view_window_open_before_first_update() {
  FakeApi api;
  route::RouteSource source(placesSet(), api);
  source.fetch(1796027280);  // yesterday 09:28
  drawColumns(source, 1796101200, ui::Language::kGerman, "route_columns_opening");
}

// --- Setup help (settings page) ------------------------------------------------------

JsonDocument json(const std::string& text) {
  JsonDocument doc;
  deserializeJson(doc, text);
  return doc;
}

void test_place_search() {
  TEST_ASSERT_EQUAL_STRING(
      "https://api.tomtom.com/search/2/search/Am%20Markt%201.json?key=k%2By&language=de-DE"
      "&limit=8&typeahead=false",
      route::searchUrl("Am Markt 1", "k+y", "de", route::Place{}).c_str());
  route::Place near{"", 50.0, 10.123456, true};
  TEST_ASSERT_EQUAL_STRING(
      "https://api.tomtom.com/search/2/search/Bahnhof.json?key=k&language=en-GB&limit=8"
      "&typeahead=false&lat=50.00000&lon=10.12346",
      route::searchUrl("Bahnhof", "k", "en", near).c_str());

  // Invented answer in the shape of TomTom's Fuzzy Search.
  const char* answer = R"({"summary": {"numResults": 5}, "results": [
    {"type": "POI", "poi": {"name": "Hauptbahnhof Musterstadt", "phone": "+49 1"},
     "address": {"streetName": "Bahnhofplatz", "streetNumber": "1", "municipality": "Musterstadt",
       "municipalitySubdivision": "Mitte-Nord", "countryCode": "DE"},
     "position": {"lat": 50.123456, "lon": 10.654321}},
    {"type": "Point Address", "address": {"streetName": "Lindenweg", "streetNumber": "12",
       "municipality": "Musterstadt", "municipalitySubdivision": "Altstadt-Lehel",
       "municipalitySecondarySubdivision": "Graggenau"},
     "position": {"lat": 50.2, "lon": 10.7}},
    {"type": "Street", "address": {"streetName": "Lindenweg", "municipality": "Beispielhausen",
       "municipalitySubdivision": "Oberdorf-Unterdorf"},
     "position": {"lat": 50.3, "lon": 10.8}},
    {"type": "Geography", "address": {"municipality": "Beispielhausen"},
     "position": {"lat": 50.4, "lon": 10.9}},
    {"type": "Street", "address": {"streetName": "Ohne Position"}}]})";
  const JsonDocument doc = json(answer);
  const JsonDocument out = json(route::placesJson(doc.as<JsonObjectConst>()));
  TEST_ASSERT_EQUAL_size_t(4, out.size());
  TEST_ASSERT_EQUAL_STRING("Hauptbahnhof Musterstadt", out[0]["name"]);
  TEST_ASSERT_EQUAL_STRING("Bahnhofplatz 1, Mitte, Musterstadt", out[0]["region"]);
  TEST_ASSERT_EQUAL_INT(5012346, static_cast<int>(std::lround(out[0]["lat"].as<double>() * 1e5)));
  TEST_ASSERT_EQUAL_STRING("Lindenweg 12", out[1]["name"]);
  TEST_ASSERT_EQUAL_STRING("Graggenau, Musterstadt", out[1]["region"]);  // quarter first
  TEST_ASSERT_EQUAL_STRING("Lindenweg", out[2]["name"]);
  TEST_ASSERT_EQUAL_STRING("Oberdorf, Beispielhausen", out[2]["region"]);
  TEST_ASSERT_EQUAL_STRING("Beispielhausen", out[3]["name"]);
  TEST_ASSERT_EQUAL_STRING("", out[3]["region"]);
  TEST_ASSERT_EQUAL_STRING("[]", route::placesJson(json("{}").as<JsonObjectConst>()).c_str());
}

void test_key_test() {
  TEST_ASSERT_EQUAL_STRING("https://api.tomtom.com/search/2/search/Berlin.json?key=k&limit=1",
                           route::keyTestSearchUrl("k").c_str());
  TEST_ASSERT_EQUAL_STRING(
      "https://api.tomtom.com/routing/1/calculateRoute/52.51628,13.37770:52.52192,13.41321/"
      "json?key=k&traffic=false&travelMode=car&routeRepresentation=summaryOnly",
      route::keyTestRouteUrl("k").c_str());
  TEST_ASSERT_EQUAL_STRING("ok", route::keyTestPart(200, true));
  TEST_ASSERT_EQUAL_STRING("key", route::keyTestPart(403, false));
  TEST_ASSERT_EQUAL_STRING("quota", route::keyTestPart(429, false));
  TEST_ASSERT_EQUAL_STRING("network", route::keyTestPart(-1, false));
  TEST_ASSERT_EQUAL_STRING("network", route::keyTestPart(200, false));  // no route in the answer
  TEST_ASSERT_EQUAL_STRING(R"({"ok":true})", route::keyTestJson("ok", "ok").c_str());
  TEST_ASSERT_EQUAL_STRING(R"({"ok":false,"routing":"ok","search":"key"})",
                           route::keyTestJson("ok", "key").c_str());
}

void test_route_test_places_and_reply() {
  route::Place p;
  TEST_ASSERT_TRUE(route::parsePlace("48,1374", "11.5755", p));
  TEST_ASSERT_TRUE(p.set);
  TEST_ASSERT_EQUAL_INT(481374, static_cast<int>(std::lround(p.latitude * 1e4)));
  route::Place bad;
  TEST_ASSERT_FALSE(route::parsePlace("", "11", bad));
  TEST_ASSERT_FALSE(route::parsePlace("91", "11", bad));
  TEST_ASSERT_FALSE(route::parsePlace("48x", "11", bad));
  TEST_ASSERT_FALSE(bad.set);
  TEST_ASSERT_EQUAL_STRING("places", route::fetchErrorName(route::FetchError::kPlaces));
  TEST_ASSERT_EQUAL_STRING("network", route::fetchErrorName(route::FetchError::kNone));
  TEST_ASSERT_EQUAL_STRING(R"({"ok":false,"error":"key"})", route::errorJson("key").c_str());

  const route::Trip trip = build({northA7(), southB19(), middleSt2290()});
  const JsonDocument out = json(route::tripJson(trip, ui::Language::kGerman));
  TEST_ASSERT_TRUE(out["ok"]);
  JsonArrayConst routes = out["routes"];
  TEST_ASSERT_EQUAL_size_t(3, routes.size());
  TEST_ASSERT_EQUAL_STRING("A7", routes[0]["name"]);
  TEST_ASSERT_EQUAL(41 * 60, routes[0]["travel_s"].as<int>());
  TEST_ASSERT_EQUAL(390, routes[0]["delay_s"].as<int>());
  TEST_ASSERT_FALSE(trip.routes.empty());
  TEST_ASSERT_EQUAL_size_t(trip.routes[0].shape.size(), routes[0]["shape"].size());
  TEST_ASSERT_EQUAL(0, routes[0]["shape"][0][2].as<int>());  // along the route
  TEST_ASSERT_EQUAL_size_t(2, routes[0]["jams"].size());
  TEST_ASSERT_EQUAL(1, routes[0]["jams"][0][2].as<int>());
  // Nothing but numbers and names: no places, no times of day.
  TEST_ASSERT_TRUE(out["fetched"].isNull());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_config_defaults);
  RUN_TEST(test_config_full);
  RUN_TEST(test_config_always_and_long_windows_every_3_minutes);
  RUN_TEST(test_jam_roads_and_closure);
  RUN_TEST(test_config_errors);
  RUN_TEST(test_key_never_stays_in_the_file);
  RUN_TEST(test_url);
  RUN_TEST(test_suggestion_first_alternatives_by_time);
  RUN_TEST(test_alternatives_limit);
  RUN_TEST(test_jams_from_two_minutes_road_works_never);
  RUN_TEST(test_shape_is_simplified);
  RUN_TEST(test_names_from_the_own_part);
  RUN_TEST(test_side_when_no_road_and_equal_names);
  RUN_TEST(test_same_corridor_twice_is_dropped);
  RUN_TEST(test_route_keeps_its_name);
  RUN_TEST(test_answer_without_route);
  RUN_TEST(test_source_fetches_in_seconds_46_to_59);
  RUN_TEST(test_source_fetches_without_traffic_after_window);
  RUN_TEST(test_source_schedule_setup_and_errors);
  RUN_TEST(test_jam_text);
  RUN_TEST(test_map_line_is_smoothed);
  RUN_TEST(test_marks_keep_clear_of_the_other_routes);
  RUN_TEST(test_view_morning);
  RUN_TEST(test_view_free_road_one_alternative_long_name_english);
  RUN_TEST(test_view_title);
  RUN_TEST(test_view_north_up);
  RUN_TEST(test_view_without_alternatives_and_stale);
  RUN_TEST(test_view_outside_window);
  RUN_TEST(test_old_trip_is_not_current);
  RUN_TEST(test_view_window_open_before_first_update);
  RUN_TEST(test_place_search);
  RUN_TEST(test_key_test);
  RUN_TEST(test_route_test_places_and_reply);
  return UNITY_END();
}
