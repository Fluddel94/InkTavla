#include "widgets/db/api.h"

#if defined(ARDUINO)
#include "core/http.h"
#include "core/secrets.h"
#include "widgets/generated_widgets.h"
#endif

namespace widgets::db {

#if defined(ARDUINO)

void ApiSource::begin() {
  core::NvsSecretStore secrets;
  configured_ = secrets.has(kSecret.name);
}

bool ApiSource::fetchBoard(const Config& config, int64_t now_s, JsonDocument& doc) {
  core::NvsSecretStore secrets;
  std::string key;
  if (!secrets.read(kSecret.name, key) || key.empty()) {
    error_ = FetchError::kAccess;
    return false;
  }
  const core::JsonPost post{requestBody(config, now_s),
                            {{"DB-Client-ID", config.client_id}, {"DB-Api-Key", key}}};
  core::HttpResult result;
  const bool ok = core::fetchJsonStream(kDeparturesUrl, doc, boardFilter(), &result, &post);
  if (!ok && result.status == 404) {
    // OpenBoards answers an empty board with 404.
    doc.clear();
    doc["departures"].to<JsonArray>();
    error_ = FetchError::kNone;
    return true;
  }
  error_ = ok ? FetchError::kNone : errorForStatus(result.status);
  return ok;
}

Source* deviceSource() {
  static ApiSource api;
  static const bool begun = (api.begin(), true);
  (void)begun;
  return &api;
}

#endif

}  // namespace widgets::db
