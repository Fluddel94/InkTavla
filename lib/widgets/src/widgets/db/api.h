#pragma once

// Requests to DB OpenBoards (DB API Marketplace): POST with the board
// request as JSON and the user's client ID and API key as headers. The
// HTTPS request itself is the core's (core/http.h).

#include <ArduinoJson.h>

#include <string>

#include "widgets/db/widget.h"

namespace widgets::db {

#if defined(ARDUINO)
// One request of the board with this API key, at most entries per kind of
// train. An empty board (HTTP 404) is an answer without departures. On
// failure, error says why.
bool fetchBoardWithKey(const Config& config, const std::string& key, int64_t now_s, int entries,
                       JsonDocument& doc, FetchError& error);

class ApiSource : public Source {
 public:
  // Reads whether the API key is set (once, at the start).
  void begin();
  bool configured() const override { return configured_; }
  bool fetchBoard(const Config& config, int64_t now_s, JsonDocument& doc) override;
  FetchError lastError() const override { return error_; }

 private:
  bool configured_ = false;
  FetchError error_ = FetchError::kNone;
};

// The API of the device, made once.
Source* deviceSource();
#endif

}  // namespace widgets::db
