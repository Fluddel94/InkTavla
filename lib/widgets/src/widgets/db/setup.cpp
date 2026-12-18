#include "widgets/db/setup.h"

#include <ArduinoJson.h>

#if defined(ARDUINO)
#include <ctime>

#include "core/psram.h"
#include "core/secrets.h"
#include "core/syslog.h"
#include "core/time.h"
#include "widgets/db/api.h"
#include "widgets/db/stations.h"
#include "widgets/generated_widgets.h"
#endif

namespace widgets::db {

const char* fetchErrorName(FetchError error) {
  switch (error) {
    case FetchError::kAccess:
      return "access";
    case FetchError::kStation:
      return "station";
    case FetchError::kQuota:
      return "quota";
    case FetchError::kNetwork:
    case FetchError::kNone:
      break;
  }
  return "network";
}

std::string testJson(const char* error, const std::string& station) {
  JsonDocument out;
  out["ok"] = error == nullptr;
  if (error == nullptr) {
    out["station"] = station;
  } else {
    out["error"] = error;
  }
  std::string text;
  serializeJson(out, text);
  return text;
}

#if defined(ARDUINO)
namespace {

// The API key typed in on the page (not saved yet), else the saved one.
// Never sent back and never logged.
bool apiKey(const std::map<std::string, std::string>& args, std::string& key) {
  key = core::settingsArgument(args, "key");
  if (key.empty()) {
    core::NvsSecretStore secrets;
    secrets.read(kSecret.name, key);
  }
  std::string reason;
  return !key.empty() && core::checkSecret(kSecret.name, key, reason);
}

}  // namespace

void addSettingsRoutes(std::vector<core::SettingsRoute>& routes) {
  // The station search: the built-in list, no request to DB.
  routes.push_back({"db/stations", [](const auto& args, std::string& json) {
                      const std::string query = core::settingsArgument(args, "q");
                      json = stationsJson(searchStations(query.substr(0, 64), 10));
                      return true;
                    }});
  // "Zugang testen" (without a station: kTestStation) and "Bahnhof prüfen":
  // one small request (one train per kind) with the values of the form.
  routes.push_back({"db/test",
                    [](const auto& args, std::string& json) {
                      Config config;
                      config.station = core::settingsArgument(args, "station");
                      const bool access_only = config.station.empty();
                      if (access_only) config.station = kTestStation;
                      config.client_id = core::settingsArgument(args, "client_id");
                      std::string key;
                      if (!apiKey(args, key)) {
                        json = testJson("no_key", "");
                        return true;
                      }
                      if (config.client_id.empty()) {
                        json = testJson("no_client", "");
                        return true;
                      }
                      const int64_t now = static_cast<int64_t>(time(nullptr));
                      if (!core::isValidUnixTime(now)) {
                        json = testJson("no_time", "");
                        return true;
                      }
                      JsonDocument doc(core::jsonAllocator());
                      FetchError error = FetchError::kNone;
                      Board board;
                      if (!fetchBoardWithKey(config, key, now, 1, doc, error) ||
                          !parseBoard(doc.as<JsonObjectConst>(), config, 1, board)) {
                        const char* name = fetchErrorName(error);
                        core::logWarning("db", "%s test failed: %s",
                                         access_only ? "access" : "station", name);
                        json = testJson(name, "");
                        return true;
                      }
                      doc.clear();
                      core::logInfo("db", "%s test: works", access_only ? "access" : "station");
                      json = testJson(nullptr, board.station);
                      return true;
                    },
                    true});
}
#endif

}  // namespace widgets::db
