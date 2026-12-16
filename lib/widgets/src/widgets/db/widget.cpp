#include "widgets/db/widget.h"

#include <algorithm>
#include <utility>

#include "core/psram.h"
#include "core/time.h"
#include "widgets/db/column_view.h"
#include "widgets/db/texts.h"

namespace widgets::db {

namespace {

// "die S2", "die RB55" (die S-Bahn, die Regionalbahn); "der RE9", "der ICE".
bool feminine(const Departure& d) {
  return d.kind == Kind::kSuburban || d.line.compare(0, 2, "RB") == 0;
}

}  // namespace

Part bandPart(const Board& board, const BandContext& context) {
  Part part;
  part.rank = 20;
  const int64_t now_s = context.now_s;
  std::vector<const Departure*> next;
  for (const Departure& d : board.departures) {
    if (d.planned >= now_s) next.push_back(&d);
  }
  std::stable_sort(next.begin(), next.end(),
                   [](const Departure* a, const Departure* b) { return a->planned < b->planned; });
  if (next.size() > static_cast<size_t>(kCancellationDepartures)) {
    next.resize(kCancellationDepartures);
  }
  const Departure* first = nullptr;
  for (const Departure* d : next) {
    if (d->cancelled && d->planned <= now_s + kCancellationAheadS) {
      first = d;
      break;
    }
  }
  if (first == nullptr) return part;
  // The next train of the same line to the same destination.
  const Departure* later = nullptr;
  for (const Departure& d : board.departures) {
    if (d.cancelled || d.planned <= first->planned || d.line != first->line ||
        d.destination != first->destination) {
      continue;
    }
    if (later == nullptr || d.planned < later->planned) later = &d;
  }
  const std::string time = clockText(first->planned);
  const bool de = context.language == ui::Language::kGerman;
  const bool die = feminine(*first);
  const std::string& line = first->line;
  part.shorter = de ? line + " um " + time + " fällt aus." : line + " at " + time + " cancelled.";
  const std::string to =
      first->destination.empty() ? "" : (de ? " nach " : " to ") + first->destination;
  const std::string main = de ? (die ? "Die " : "Der ") + line + " um " + time + to + " fällt aus"
                              : "The " + line + " at " + time + to + " is cancelled";
  if (later != nullptr) {
    part.longer = main +
                  (de ? (die ? ", die nächste fährt um " : ", der nächste fährt um ")
                      : ", the next one leaves at ") +
                  clockText(later->expected) + ".";
  }
  part.text = main + ".";
  return part;
}

FetchError errorForStatus(int status) {
  if (status == 401 || status == 403) return FetchError::kAccess;
  if (status == 429) return FetchError::kQuota;
  if (status == 400) return FetchError::kStation;
  return FetchError::kNetwork;
}

DbSource::DbSource(Config config, Source& api) : config_(std::move(config)), api_(api) {}

bool DbSource::isSetUp() const {
  return !config_.station.empty() && !config_.client_id.empty() && api_.configured() &&
         config_.anyTrains();
}

SetupMessage DbSource::setupMessage(ui::Language language) const {
  Label what = Label::kStationMissing;
  if (config_.client_id.empty() || !api_.configured()) {
    what = Label::kAccessMissing;
  } else if (!config_.anyTrains()) {
    what = Label::kTrainsMissing;
  }
  return {label(language, what), ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

Problem DbSource::problem(ui::Language language) const {
  switch (error_) {
    case FetchError::kAccess:
      return {label(language, Label::kCheckAccess),
              ui::text(language, ui::Text::kCheckOnSettingsPage), true};
    case FetchError::kQuota:
      return {label(language, Label::kQuota), "", false};
    case FetchError::kStation:
      return {label(language, Label::kCheckStation),
              ui::text(language, ui::Text::kCheckOnSettingsPage), true};
    case FetchError::kNetwork:
    case FetchError::kNone:
      break;
  }
  return {};
}

bool DbSource::fetch(int64_t wall_s) {
  // Without the time (just after a start) the window would begin in 1970,
  // which the API rejects like an unknown station: wait for the clock.
  if (!core::isValidUnixTime(wall_s)) return false;
  JsonDocument doc(core::jsonAllocator());  // large: PSRAM on the device
  if (!api_.fetchBoard(config_, wall_s, doc)) {
    error_ = api_.lastError();
    return false;
  }
  Board board;
  if (!parseBoard(doc.as<JsonObjectConst>(), config_, kMaxDepartures, board)) {
    error_ = FetchError::kNetwork;
    return false;
  }
  // The name stays if an answer has none (e.g. an empty board).
  if (board.station.empty()) board.station = board_.station;
  board_ = std::move(board);
  error_ = FetchError::kNone;
  return true;
}

Part DbSource::bandPart(const BandContext& context) const { return db::bandPart(board_, context); }

BandName DbSource::bandName(ui::Language language) const {
  if (language == ui::Language::kGerman) {
    return {"Die Bahn-Abfahrten lassen sich gerade nicht abrufen",
            "Die Bahn-Abfahrten lassen sich nicht abrufen – bitte die Einstellungen prüfen",
            "Bahn-Abfahrten"};
  }
  return {"The train departures cannot be loaded right now",
          "The train departures cannot be loaded – please check the settings", "train departures"};
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues) {
  Config config = parseConfig(section, issues);
  if (api == nullptr) return nullptr;
  return std::make_unique<DbSource>(std::move(config), *api);
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<BoardColumnView>(static_cast<const DbSource&>(source), step);
}

}  // namespace widgets::db
