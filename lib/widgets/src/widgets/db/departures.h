#pragma once

// The departure board of DB OpenBoards: the request, the fields kept from the
// answer and the departures as the widget shows them.
//
// Answer (OpenBoards 1.0.3, checked with real answers on 2026-12-15): times
// are ISO 8601 with offset ("2026-12-15T15:20:00+01:00"); "time" is the best
// known time, "timeSchedule" the planned one, so the delay is their
// difference. S-Bahn and regional trains have a line ("S5", "RE76"),
// long-distance trains only a category and number ("ICE", 586). The
// destination is an EVA number whose name is in "stopPlaces"; messages are
// IDs into the lists of "messages" (disruptions, causes of delays, notes).
// Only the disruptions are kept: a cause of delay ("Verspätung aus
// vorheriger Fahrt") explains a delay the row shows anyway. Of these, the
// lowest rank ("displayPriority" 60, effect "other" or "modified service")
// is left out too: it holds notes on equipment and access ("Fahrzeug ohne
// WLAN") as well as long planned construction work.

#include <ArduinoJson.h>

#include <cstdint>
#include <string>
#include <vector>

#include "widgets/db/config.h"

namespace widgets::db {

enum class Kind : uint8_t {
  kLongDistance,  // HIGH_SPEED_TRAIN, INTERCITY_TRAIN, INTER_REGIONAL_TRAIN
  kRegional,      // REGIONAL_TRAIN
  kSuburban,      // CITY_TRAIN (S-Bahn)
};

// A disruption reported for a train.
struct Message {
  std::string text;
  int priority = 0;  // "displayPriority": the lower, the more important
};

struct Departure {
  // As shown: the line ("S5", "RE76"), else category and number ("ICE 586");
  // a line of digits only gets the category ("FLX 30", "S3").
  std::string line;
  // The category ("ICE", "RE", "S"): the short form when the line is too
  // long for its symbol.
  std::string category;
  Kind kind = Kind::kRegional;
  // Name of the destination, without the part of a station ("München Hbf
  // Gl.27-36" -> "München Hbf").
  std::string destination;
  int64_t planned = 0;   // seconds since 1970-01-01 UTC
  int64_t expected = 0;  // best known time; planned if there is none
  std::string platform;  // "" if none
  bool platform_changed = false;
  bool cancelled = false;  // at this station or the whole trip
  // Its disruptions, in the order of the answer, each once.
  std::vector<Message> messages;
  // The other parts of the same train that go elsewhere (a train that is
  // split on the way): line and destination, each destination once.
  struct Branch {
    std::string line;
    std::string destination;
  };
  std::vector<Branch> branches;

  // Whole minutes, never negative (early is on time).
  int delayMinutes() const;
};

struct Board {
  std::string station;  // name of the station, "" if the answer has none
  std::vector<Departure> departures;
};

inline constexpr char kDeparturesUrl[] =
    "https://apis.deutschebahn.com/db-api-marketplace/apis/open-boards/v1/departures";

// Departures asked for: the next eight hours (the longest the API allows,
// for stations with few trains), at most this many per kind of train (the
// answer has ~2 KB per departure before the filter). With "hide all except
// …" a few more, since most of them are filtered out.
inline constexpr int kWindowMinutes = 480;
inline constexpr int kEntriesPerType = 10;
inline constexpr int kEntriesPerTypeOnly = 15;

// kEntriesPerType, or kEntriesPerTypeOnly with "hide all except …".
int entriesPerType(const Config& config);

// The JSON body of the request at now_s: the station, the chosen kinds of
// trains, the time window from the current minute, at most entries per kind
// of train (API type), German texts.
std::string requestBody(const Config& config, int64_t now_s, int entries);

// The fields of the answer that are read (for deserializeJson).
const JsonDocument& boardFilter();

// "15:24": a time in the device's time zone; "--:--" if it cannot be shown.
std::string clockText(int64_t utc);

// Seconds since 1970-01-01 UTC of "2026-12-15T15:20:00+01:00" ("Z" or an
// offset); -1 if it is not such a time.
int64_t parseTime(const char* text);

// True if the departure passes the filter words (see Config): a word matches
// the line ("S1", spaces left out, "S1" is not "S11"), its letters ("ICE",
// "RB"), the category, the category with the number ("ICE586") or a part of
// the destination.
bool passesFilter(const Departure& departure, const Config& config);

// Reads the answer: the departures of the chosen kinds that pass the filter,
// ordered by their best known time, at most max_departures. The parts of one
// train are one departure: the API lists each part under its own number
// ("IC 416" and "EN 40416", or "RB55", "RB56" and "RB57" split on the way)
// and links them with "travelsWith"; parts without the link count as one
// train if they leave at the same planned minute from the same platform
// with the same line. Cancelled parts stay apart from running ones. Of the
// parts the one with the shortest label is shown (the train, not the
// through coach "EN 40416"), the others with another destination become
// its branches. The API cuts
// each kind of train after its entries ("meta.truncatedTransportTypes");
// departures after the last one of such a kind are left out, so that no
// trains are missing in between. False if doc is not a departure board.
bool parseBoard(JsonObjectConst doc, const Config& config, size_t max_departures, Board& out);

}  // namespace widgets::db
