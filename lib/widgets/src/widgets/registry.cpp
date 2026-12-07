#include "widgets/registry.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>

#include "widgets/calendar/column_view.h"
#include "widgets/calendar/config.h"
#include "widgets/mvg/column_view.h"
#include "widgets/route/column_view.h"
#include "widgets/route/config.h"
#include "widgets/weather/column_view.h"

#if defined(ARDUINO)
#include <ctime>

#include "core/http.h"
#include "core/psram.h"
#include "core/secrets.h"
#include "core/syslog.h"
#include "widgets/calendar/address_test.h"
#include "widgets/calendar/api.h"
#include "widgets/mvg/api.h"
#include "widgets/mvg/setup.h"
#include "widgets/route/api.h"
#include "widgets/route/setup.h"
#include "widgets/weather/api.h"
#include "widgets/weather/setup.h"
#endif

namespace widgets {

namespace {

std::unique_ptr<DataSource> createMvg(JsonObjectConst root, const Services& services,
                                      core::ConfigIssues& issues) {
  mvg::Config config = mvg::parseConfig(core::widgetSection(root, "mvg"), issues);
  if (services.mvg == nullptr) return nullptr;
  return std::make_unique<mvg::MvgSource>(std::move(config), *services.mvg);
}

std::unique_ptr<DataSource> createWeather(JsonObjectConst root, const Services& services,
                                          core::ConfigIssues& issues) {
  weather::Config config = weather::parseConfig(core::widgetSection(root, "weather"), issues);
  if (services.weather == nullptr) return nullptr;
  return std::make_unique<weather::WeatherSource>(std::move(config), *services.weather);
}

std::unique_ptr<DataSource> createCalendar(JsonObjectConst root, const Services& services,
                                           core::ConfigIssues& issues) {
  calendar::Config config = calendar::parseConfig(core::widgetSection(root, "calendar"), issues);
  if (services.calendar == nullptr) return nullptr;
  return std::make_unique<calendar::CalendarSource>(*services.calendar, std::move(config));
}

std::unique_ptr<DataSource> createRoute(JsonObjectConst root, const Services& services,
                                        core::ConfigIssues& issues) {
  route::Config config = route::parseConfig(core::widgetSection(root, "route"), issues);
  if (services.route == nullptr) return nullptr;
  return std::make_unique<route::RouteSource>(std::move(config), *services.route);
}

}  // namespace

const std::vector<WidgetType>& widgetTypes() {
  static const std::vector<WidgetType> types = {
      {"mvg", ui::SizeStep::kM, true, false, createMvg,
       [](const DataSource& s, ui::SizeStep step) -> std::unique_ptr<View> {
         const auto& source = static_cast<const mvg::MvgSource&>(s);
         return std::make_unique<mvg::DeparturesColumnView>(source, step);
       }},
      {"weather", ui::SizeStep::kS, true, true, createWeather,
       [](const DataSource& s, ui::SizeStep step) -> std::unique_ptr<View> {
         const auto& source = static_cast<const weather::WeatherSource&>(s);
         return std::make_unique<weather::ForecastColumnView>(source, step);
       }},
      // The calendar names its next event in the band (2026-11-16).
      {"calendar", ui::SizeStep::kS, true, false, createCalendar,
       [](const DataSource& s, ui::SizeStep step) -> std::unique_ptr<View> {
         const auto& source = static_cast<const calendar::CalendarSource&>(s);
         return std::make_unique<calendar::AgendaColumnView>(source, step);
       },
       &calendar::kSecret},
      // Drive time by car with TomTom (2026-12-04); a jam of 5 min or more
      // in the band (R4, 2026-12-05).
      {"route", ui::SizeStep::kM, true, false, createRoute,
       [](const DataSource& s, ui::SizeStep step) -> std::unique_ptr<View> {
         const auto& source = static_cast<const route::RouteSource&>(s);
         return std::make_unique<route::DriveTimeColumnView>(source, step);
       },
       &route::kSecret},
  };
  return types;
}

const core::SecretList& widgetSecrets() {
  static const core::SecretList secrets = [] {
    core::SecretList list;
    for (const WidgetType& type : widgetTypes()) {
      if (type.secret != nullptr) list.push_back(*type.secret);
    }
    return list;
  }();
  return secrets;
}

const WidgetType* findWidgetType(std::string_view id) {
  for (const WidgetType& type : widgetTypes()) {
    if (id == type.id) return &type;
  }
  return nullptr;
}

bool bandEnabled(JsonObjectConst root, const WidgetType& type, core::ConfigIssues& issues) {
  const JsonObjectConst section = root["widgets"][type.id].as<JsonObjectConst>();
  if (section.isNull() || section["band"].isNull()) return true;
  const std::string path = std::string("widgets.") + type.id;
  if (!type.band) {
    issues.push_back(
        {core::configPath(path, "band"), "this widget has nothing for the band; ignored"});
    return true;
  }
  return core::readBool(section, "band", true, path, issues);
}

ui::LayoutOptions layoutOptions(const std::vector<std::string>& slots, bool dividers) {
  ui::LayoutOptions options;
  options.dividers = dividers;
  if (slots.size() == 2) {
    options.columns = 2;
    return options;
  }
  options.columns = 3;
  for (size_t i = 0; i < slots.size() && i < 3; i++) {
    const WidgetType* type = findWidgetType(slots[i]);
    if (type != nullptr && type->min_step >= ui::SizeStep::kM) {
      options.wide_column = static_cast<int>(i);
      break;
    }
  }
  return options;
}

std::string settingsLayoutJson() {
  JsonDocument doc;
  JsonArray widgets = doc["widgets"].to<JsonArray>();
  for (const WidgetType& type : widgetTypes()) {
    JsonObject w = widgets.add<JsonObject>();
    w["id"] = type.id;
    w["min"] = ui::sizeStepName(type.min_step);
    w["band"] = type.band;
    if (type.band_alone) w["band_alone"] = true;
  }
  JsonArray layouts = doc["layouts"].to<JsonArray>();
  for (int columns = ui::kMaxColumns; columns >= ui::kMinColumns; columns--) {
    ui::LayoutOptions options;
    options.columns = columns;
    JsonObject l = layouts.add<JsonObject>();
    JsonArray steps = l["steps"].to<JsonArray>();
    for (ui::SizeStep step : ui::screenLayout(options).steps) steps.add(ui::sizeStepName(step));
    if (columns == 3) l["wide"] = ui::sizeStepName(ui::SizeStep::kM);
  }
  JsonObject steps = doc["steps"].to<JsonObject>();
  for (ui::SizeStep step : {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}) {
    steps[ui::sizeStepName(step)] = ui::stepWidth(step);
  }
  JsonObject screen = doc["screen"].to<JsonObject>();
  screen["width"] = ui::kScreenWidth;
  screen["height"] = ui::kScreenHeight;
  screen["band"] = ui::kBriefingBandHeight;
  screen["margin"] = ui::kMargin;
  screen["gap"] = ui::kColumnGap;
  std::string text;
  serializeJson(doc, text);
  // Members only, without the braces (empty if out of memory).
  if (text.size() < 2) return "";
  return text.substr(1, text.size() - 2);
}

#if defined(ARDUINO)
namespace {

std::string argument(const std::map<std::string, std::string>& args, const char* name) {
  const auto it = args.find(name);
  return it == args.end() ? "" : it->second;
}

// The TomTom key typed in on the page (not saved yet), else the saved one.
// Never sent back and never logged.
bool tomtomKey(const std::map<std::string, std::string>& args, std::string& key) {
  key = argument(args, "key");
  if (key.empty()) {
    core::NvsSecretStore secrets;
    secrets.read(route::kSecret.name, key);
  }
  std::string reason;
  return !key.empty() && core::checkSecret(route::kSecret.name, key, reason);
}

}  // namespace

std::vector<core::SettingsRoute> settingsRoutes() {
  std::vector<core::SettingsRoute> routes;
  routes.push_back(
      {"mvg/stations", [](const auto& args, std::string& json) {
         const std::string query = argument(args, "q");
         if (query.size() < 2 || query.size() > 64) {
           json = "[]";
           return true;
         }
         JsonDocument doc;
         if (!core::fetchJsonStream(mvg::locationsUrl(query), doc, mvg::locationsFilter())) {
           return false;
         }
         json = mvg::stationsJson(doc.as<JsonArrayConst>());
         return true;
       }});
  routes.push_back({"mvg/lines", [](const auto& args, std::string& json) {
                      const std::string station = argument(args, "station");
                      if (!mvg::isValidStationId(station)) return false;
                      mvg::LineCatalog catalog;
                      JsonDocument doc;
                      if (!core::fetchJsonStream(mvg::linesUrl(station), doc, mvg::linesFilter())) {
                        return false;
                      }
                      catalog.addLines(doc.as<JsonArrayConst>());
                      // Example destinations; a failed request only leaves
                      // some out.
                      for (int offset : mvg::kSampleOffsets) {
                        doc.clear();
                        if (core::fetchJsonStream(mvg::sampleDeparturesUrl(station, offset), doc,
                                                  mvg::sampleDeparturesFilter())) {
                          catalog.addDepartures(doc.as<JsonArrayConst>());
                        }
                      }
                      json = catalog.toJson();
                      return true;
                    }});
  // Station by its global ID (settings page, "Advanced"): its name, which
  // also confirms that the MVG knows it.
  routes.push_back({"mvg/station", [](const auto& args, std::string& json) {
                      const std::string station = argument(args, "id");
                      if (!mvg::isValidStationId(station)) return false;
                      JsonDocument filter;
                      filter["name"] = true;
                      JsonDocument doc;
                      if (!core::fetchJsonStream(mvg::stationNameUrl(station), doc, filter)) {
                        return false;
                      }
                      const char* name = doc["name"];
                      if (name == nullptr || *name == '\0') return false;
                      JsonDocument out;
                      out["id"] = station;
                      out["name"] = name;
                      json.clear();
                      serializeJson(out, json);
                      return true;
                    }});
  routes.push_back(
      {"weather/places", [](const auto& args, std::string& json) {
         const std::string query = argument(args, "q");
         if (query.size() < 2 || query.size() > 64) {
           json = "[]";
           return true;
         }
         JsonDocument doc;
         if (!core::fetchJsonStream(weather::placeSearchUrl(query, argument(args, "lang")), doc,
                                    weather::placeSearchFilter())) {
           return false;
         }
         json = weather::placesJson(doc.as<JsonObjectConst>());
         return true;
       }});
  // "Adresse testen": the address typed in (not saved), else the saved one.
  // Never sent back and never logged (it is a secret).
  routes.push_back({"calendar/test",
                    [](const auto& args, std::string& json) {
                      std::string url = argument(args, "url");
                      if (url.empty()) {
                        core::NvsSecretStore secrets;
                        secrets.read(calendar::kSecret.name, url);
                      }
                      std::string reason;
                      if (url.empty() || !core::checkSecret(calendar::kSecret.name, url, reason)) {
                        json = url.empty() ? R"({"ok":false,"error":"no_address"})"
                                           : R"({"ok":false,"error":"invalid"})";
                        return true;
                      }
                      calendar::UrlSource source(url);
                      const calendar::AddressTest test =
                          calendar::testAddress(source, static_cast<int64_t>(time(nullptr)));
                      if (test.outcome == calendar::TestOutcome::kOk) {
                        core::logInfo("calendar", "address test: works, %u events in %d days",
                                      static_cast<unsigned>(test.events), calendar::kTestDays);
                      } else {
                        core::logWarning("calendar", "address test failed: %s",
                                         calendar::testOutcomeName(test.outcome));
                      }
                      json = calendar::addressTestJson(test);
                      return true;
                    },
                    true});
  // TomTom (drive time, R3): POST, since the key may be in the request.
  routes.push_back(
      {"route/places",
       [](const auto& args, std::string& json) {
         const std::string query = argument(args, "q");
         if (query.size() < 2 || query.size() > 64) {
           json = "[]";
           return true;
         }
         std::string key;
         if (!tomtomKey(args, key)) {
           json = route::errorJson("no_key");
           return true;
         }
         route::Place near;
         route::parsePlace(argument(args, "near_lat"), argument(args, "near_lon"), near);
         JsonDocument doc;
         core::HttpResult result;
         if (!core::fetchJsonStream(route::searchUrl(query, key, argument(args, "lang"), near), doc,
                                    route::searchFilter(), &result)) {
           const route::FetchError error = route::errorForStatus(result.status);
           if (error == route::FetchError::kNetwork) return false;
           json = route::errorJson(route::fetchErrorName(error));
           return true;
         }
         json = route::placesJson(doc.as<JsonObjectConst>());
         return true;
       },
       true});
  // "Schlüssel testen": one search and one short route.
  routes.push_back(
      {"route/keytest",
       [](const auto& args, std::string& json) {
         std::string key;
         if (!tomtomKey(args, key)) {
           json = route::errorJson("no_key");
           return true;
         }
         JsonDocument filter;
         filter["routes"][0]["summary"]["lengthInMeters"] = true;
         JsonDocument doc;
         core::HttpResult result;
         bool ok = core::fetchJsonStream(route::keyTestRouteUrl(key), doc, filter, &result) &&
                   doc["routes"][0]["summary"]["lengthInMeters"].is<int>();
         const char* routing = route::keyTestPart(result.status, ok);
         filter.clear();
         filter["results"][0]["type"] = true;
         doc.clear();
         result = core::HttpResult{};
         ok = core::fetchJsonStream(route::keyTestSearchUrl(key), doc, filter, &result);
         const char* search = route::keyTestPart(result.status, ok);
         core::logInfo("route", "key test: routing %s, search %s", routing, search);
         json = route::keyTestJson(routing, search);
         return true;
       },
       true});
  // "Route testen": one request with the places of the form (not saved);
  // the result goes to the page only (TomTom terms, clause 11.4).
  routes.push_back(
      {"route/test",
       [](const auto& args, std::string& json) {
         route::Config config;
         if (!route::parsePlace(argument(args, "from_lat"), argument(args, "from_lon"),
                                config.from) ||
             !route::parsePlace(argument(args, "to_lat"), argument(args, "to_lon"), config.to)) {
           json = route::errorJson("no_places");
           return true;
         }
         const std::string alternatives = argument(args, "alternatives");
         config.alternatives = alternatives == "0" ? 0 : alternatives == "1" ? 1 : 2;
         std::string key;
         if (!tomtomKey(args, key)) {
           json = route::errorJson("no_key");
           return true;
         }
         JsonDocument doc(core::jsonAllocator());
         core::HttpResult result;
         route::Trip trip;
         const int64_t now = static_cast<int64_t>(time(nullptr));
         if (!core::fetchJsonStream(route::routeUrl(config, key), doc, route::responseFilter(),
                                    &result)) {
           const route::FetchError error = route::errorForStatus(result.status);
           core::logWarning("route", "route test failed: %s", route::fetchErrorName(error));
           json = route::errorJson(route::fetchErrorName(error));
           return true;
         }
         if (!route::buildTrip(doc.as<JsonObjectConst>(), config.alternatives, route::Trip{}, now,
                               trip)) {
           core::logWarning("route", "route test failed: places");
           json = route::errorJson("places");
           return true;
         }
         doc.clear();
         core::logInfo("route", "route test: works, %u routes",
                       static_cast<unsigned>(trip.routes.size()));
         json = route::tripJson(trip, ui::languageFromCode(argument(args, "lang")));
         return true;
       },
       true});
  return routes;
}

Services deviceServices() {
  static mvg::ApiSource mvg_api;
  static weather::ApiSource weather_api;
  static calendar::ApiSource calendar_api;
  static route::ApiSource route_api;
  static bool started = false;
  if (!started) {
    calendar_api.begin();  // before the sources ask whether it is set up
    route_api.begin();
    started = true;
  }
  Services s;
  s.mvg = &mvg_api;
  s.weather = &weather_api;
  s.calendar = &calendar_api;
  s.route = &route_api;
  return s;
}
#endif

}  // namespace widgets
