#include "widgets/route/config.h"

#include <cstdio>
#include <cstring>

namespace widgets::route {

namespace {

constexpr char kPath[] = "widgets.route";
// Longer windows a day than this are updated every 3 minutes (20 h every
// 2 min = 18,600 requests in 31 days).
constexpr int kLongWindowMinutes = 20 * 60;

constexpr const char* kDayNames[] = {"sun", "mon", "tue", "wed", "thu", "fri", "sat"};

int dayIndex(std::string_view name) {
  for (int i = 0; i < 7; i++) {
    if (name == kDayNames[i]) return i;
  }
  return -1;
}

// "mon-fri", "daily" or a single day ("sat"); a range may wrap ("sat-sun").
bool parseDays(std::string_view text, uint8_t& days) {
  if (text == "daily") {
    days = 0x7F;
    return true;
  }
  const size_t dash = text.find('-');
  const int a = dayIndex(text.substr(0, dash));
  const int b = dash == std::string_view::npos ? a : dayIndex(text.substr(dash + 1));
  if (a < 0 || b < 0) return false;
  days = 0;
  for (int d = a;; d = (d + 1) % 7) {
    days |= static_cast<uint8_t>(1u << d);
    if (d == b) break;
  }
  return true;
}

// "06:00" -> 360; "24:00" is allowed as an end. -1 if invalid.
int parseClock(const char* text) {
  int h = 0, m = 0;
  char rest = 0;
  if (text == nullptr || std::sscanf(text, "%d:%d%c", &h, &m, &rest) != 2) return -1;
  if (h < 0 || m < 0 || m > 59 || h > 24 || (h == 24 && m != 0)) return -1;
  return h * 60 + m;
}

void readPlace(JsonObjectConst section, const char* key, Place& place, core::ConfigIssues& issues) {
  JsonVariantConst value = section[key];
  if (value.isNull()) return;
  const std::string path = core::configPath(kPath, key);
  if (!value.is<JsonObjectConst>()) {
    issues.push_back({path, "must be an object with latitude and longitude"});
    return;
  }
  JsonObjectConst obj = value.as<JsonObjectConst>();
  core::reportUnknownKeys(obj, {"name", "latitude", "longitude"}, path, issues);
  place.name = core::readString(obj, "name", "", 32, path, issues);
  JsonVariantConst lat = obj["latitude"];
  JsonVariantConst lon = obj["longitude"];
  const bool lat_ok = lat.is<double>() && lat.as<double>() >= -90 && lat.as<double>() <= 90;
  const bool lon_ok = lon.is<double>() && lon.as<double>() >= -180 && lon.as<double>() <= 180;
  if (!lat_ok)
    issues.push_back({core::configPath(path, "latitude"), "must be a number between -90 and 90"});
  if (!lon_ok)
    issues.push_back(
        {core::configPath(path, "longitude"), "must be a number between -180 and 180"});
  if (lat_ok && lon_ok) {
    place.latitude = lat.as<double>();
    place.longitude = lon.as<double>();
    place.set = true;
  }
}

void readWindow(JsonObjectConst section, core::TimeWindow& window, core::ConfigIssues& issues) {
  JsonVariantConst value = section["window"];
  if (value.isNull()) return;
  const std::string path = core::configPath(kPath, "window");
  if (value.is<const char*>() && std::strcmp(value.as<const char*>(), "always") == 0) {
    window = core::TimeWindow{};
    return;
  }
  if (!value.is<JsonObjectConst>()) {
    issues.push_back({path, "must be \"always\" or an object with days, from and to"});
    return;
  }
  JsonObjectConst obj = value.as<JsonObjectConst>();
  core::reportUnknownKeys(obj, {"days", "from", "to"}, path, issues);
  core::TimeWindow w = defaultWindow();
  if (!obj["days"].isNull()) {
    const char* days = obj["days"].as<const char*>();
    if (days == nullptr || !parseDays(days, w.days)) {
      issues.push_back({core::configPath(path, "days"),
                        "must be \"daily\", a day (\"mon\") or a range (\"mon-fri\")"});
      return;
    }
  }
  if (!obj["from"].isNull()) w.from_min = static_cast<int16_t>(parseClock(obj["from"]));
  if (!obj["to"].isNull()) w.to_min = static_cast<int16_t>(parseClock(obj["to"]));
  if (w.from_min < 0 || w.to_min < 0 || w.from_min >= w.to_min) {
    issues.push_back({path, "from and to must be times like \"06:00\", from before to"});
    return;
  }
  window = w;
}

}  // namespace

core::TimeWindow defaultWindow() {
  core::TimeWindow w;
  w.days = 0x3E;  // Monday .. Friday
  w.from_min = 6 * 60;
  w.to_min = 9 * 60 + 30;
  return w;
}

uint32_t intervalSeconds(const core::TimeWindow& window) {
  if (window.always() || window.to_min - window.from_min > kLongWindowMinutes) return 180;
  return 120;
}

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues) {
  Config c;
  if (section.isNull()) return c;
  core::reportUnknownKeys(section,
                          {"from", "to", "title", "alternatives", "window", "band", "north_up"},
                          kPath, issues);
  readPlace(section, "from", c.from, issues);
  readPlace(section, "to", c.to, issues);
  c.title = core::readString(section, "title", "", 32, kPath, issues);
  c.alternatives = core::readInt(section, "alternatives", 2, 0, 2, kPath, issues);
  readWindow(section, c.window, issues);
  c.north_up = core::readBool(section, "north_up", false, kPath, issues);
  return c;
}

}  // namespace widgets::route
