#pragma once

// The departures widget for DB OpenBoards: the trains (long-distance,
// regional, S-Bahn) of one station in Germany, fetched once a minute with
// the user's own access (client ID and API key), shown as one list or in two
// sections (long-distance / regional), with the disruption messages of the
// shown trains above them.

#include <ArduinoJson.h>

#include <memory>
#include <string>

#include "ui/layout.h"
#include "widgets/db/config.h"
#include "widgets/db/departures.h"
#include "widgets/widget.h"

namespace widgets::db {

enum class FetchError : uint8_t {
  kNone,
  kNetwork,  // no connection, timeout, server error: tried again
  kAccess,   // client ID or API key missing or rejected (401/403)
  kQuota,    // 429: too many requests
  kStation,  // 400: the station is not known
};

FetchError errorForStatus(int status);

// Where the departure board comes from: OpenBoards on the device, saved
// answers in tests.
class Source {
 public:
  virtual ~Source() = default;
  // True if an API key is set.
  virtual bool configured() const = 0;
  // Reads the board of config.station at now_s into doc (filtered with
  // boardFilter()). An empty board (HTTP 404) is an answer without
  // departures. False if the request failed.
  virtual bool fetchBoard(const Config& config, int64_t now_s, JsonDocument& doc) = 0;
  virtual FetchError lastError() const { return FetchError::kNetwork; }
};

// Cancellations in the band: only among the next departures, up to this
// long ahead.
inline constexpr int kCancellationDepartures = 2;
inline constexpr int64_t kCancellationAheadS = 3600;

// The part of the band's sentence (rank 20) if one of the next
// kCancellationDepartures departures (from now on) is cancelled and leaves
// within kCancellationAheadS: "Der RE9 um 15:15 nach Augsburg fällt aus."
// ("Die S2", "Die RB55"; English "The RE9 …"), shorter "RE9 um 15:15 fällt
// aus.", longer with the next train of the same line to the same
// destination ("…, der nächste fährt um 15:45.").
Part bandPart(const Board& board, const BandContext& context);

class DbSource : public DataSource {
 public:
  // At most this many long-distance and as many other trains are kept.
  static constexpr size_t kMaxDepartures = 12;

  // api must outlive the source.
  DbSource(Config config, Source& api);

  const char* id() const override { return "db"; }
  SetupMessage setupMessage(ui::Language language) const override;
  Problem problem(ui::Language language) const override;

  bool fetches() const override { return true; }
  // Once a minute at a second between 20 and 45 (the departures' seconds,
  // chosen at random per start so that not all devices ask at once), drawn
  // with the redraw at second 1; retries after 10 s, doubling up to a minute.
  core::Schedule schedule() const override { return {60, 20, 10, 25}; }
  bool drawsAtOnce() const override { return false; }
  bool isSetUp() const override;
  bool fetch(int64_t wall_s) override;
  Part bandPart(const BandContext& context) const override;
  BandName bandName(ui::Language language) const override;

  const Config& config() const { return config_; }
  const Board& board() const { return board_; }

 private:
  Config config_;
  Source& api_;
  Board board_;
  FetchError error_ = FetchError::kNone;
};

// For the list of widgets (generated_widgets.cpp, from widget.json).
std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::db
