#include "widgets/route/widget.h"

#include <algorithm>
#include <cstring>
#include <utility>

#include "core/psram.h"
#include "core/time.h"
#include "widgets/route/column_view.h"
#include "widgets/route/texts.h"

namespace widgets::route {

namespace {

std::string lower(const std::string& text) {
  std::string out = text;
  for (char& c : out) {
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
  }
  return out;
}

bool endsWith(const std::string& text, const char* end) {
  const size_t n = std::strlen(end);
  return text.size() >= n && text.compare(text.size() - n, n, end) == 0;
}

// A road number: one to three capitals and a digit ("A99", "B2R", "St2290").
bool roadNumber(const std::string& road) {
  for (size_t letters = 1; letters <= 3 && letters < road.size(); letters++) {
    if (road[letters] >= '0' && road[letters] <= '9') return true;
    const char c = road[letters];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'))) return false;
  }
  return false;
}

// "auf der A99" / "on the A99"; "" if the German article is unknown (a
// street name with an ending not listed below).
std::string onRoad(const std::string& road, bool de) {
  if (road.empty()) return "";
  if (!de) return roadNumber(road) ? "on the " + road : "on " + road;
  if (roadNumber(road) && road[0] >= 'A' && road[0] <= 'Z') return "auf der " + road;
  const std::string name = lower(road);
  static const char* kFeminine[] = {"straße",   "strasse", "str.",     "allee",    "gasse",
                                    "chaussee", "brücke",  "tangente", "umgehung", "spange",
                                    "steige",   "bahn",    "achse"};
  static const char* kMasculine[] = {"ring",   "weg",  "damm", "tunnel",    "platz",
                                     "gürtel", "steg", "kai",  "zubringer", "graben"};
  for (const char* end : kFeminine) {
    if (endsWith(name, end)) return "auf der " + road;
  }
  for (const char* end : kMasculine) {
    if (!endsWith(name, end)) continue;
    // "Mittlerer Ring" -> "auf dem Mittleren Ring"; "Frankfurter Ring" stays.
    std::string dative = road;
    for (size_t pos = dative.find("erer "); pos != std::string::npos;
         pos = dative.find("erer ", pos + 5)) {
      dative.replace(pos, 5, "eren ");
    }
    return "auf dem " + dative;
  }
  return "";
}

}  // namespace

Part bandPart(const Trip& trip, const BandContext& context) {
  Part part;
  part.rank = 20;
  if (trip.routes.empty()) return part;
  const Route& main = trip.routes[0];
  const bool jam = main.delay_s >= kTrafficMinDelayS;
  if (!jam && !main.closure) return part;
  const bool de = context.language == ui::Language::kGerman;
  const int minutes = std::min(99, (main.delay_s + 30) / 60);
  const std::string m = std::to_string(minutes);

  if (main.closure) {
    const std::string& road = main.closure_road;
    const std::string where = onRoad(road, de);
    const std::string closed =
        de ? "Sperrung " + (where.empty() ? std::string("auf der Strecke") : where)
           : "Road closed " + (where.empty() ? std::string("on the way") : where);
    part.text = closed + ".";
    part.longer = jam ? closed + (de ? ", " + m + " Minuten Stau." : ", " + m + " min delay.") : "";
    part.shorter = road.empty() ? "" : road + (de ? " gesperrt." : " closed.");
    part.shortest = de ? "Sperrung." : "Road closed.";
    return part;
  }

  // The road of the largest jam that has one; "vor allem" if the jams are on
  // more than one road (or some on none).
  std::string road;
  int largest = -1;
  bool several = false;
  for (const Jam& j : main.jams) {
    if (!j.road.empty() && j.delay_s > largest) {
      largest = j.delay_s;
      road = j.road;
    }
  }
  for (const Jam& j : main.jams) {
    if (j.road != road) several = true;
  }
  std::string where = onRoad(road, de);
  if (!where.empty() && several) where = (de ? "vor allem " : "mostly ") + where;
  const std::string place =
      where.empty() ? (de ? " unterwegs" : " on the way") : (several ? ", " : " ") + where;
  part.longer = de ? m + " Minuten Stau" + place + "." : "A " + m + "-minute delay" + place + ".";
  part.text = de ? m + " min Stau" + place + "." : m + " min delay" + place + ".";
  part.shorter =
      road.empty() ? "" : road + (de ? ": +" + m + " min Stau." : ": +" + m + " min delay.");
  part.shortest = de ? "+" + m + " min Stau." : "+" + m + " min delay.";
  return part;
}

bool tripIsCurrent(const Trip& trip, const core::TimeWindow& window, int64_t now_s) {
  if (!core::inWindow(window, now_s) || !core::inWindow(window, trip.fetched_s)) return false;
  if (now_s - trip.fetched_s <= 2 * static_cast<int64_t>(intervalSeconds(window))) return true;
  core::LocalTime now, fetched;
  return core::toLocalTime(now_s, now) && core::toLocalTime(trip.fetched_s, fetched) &&
         now.year == fetched.year && now.month == fetched.month && now.day == fetched.day;
}

Part RouteSource::bandPart(const BandContext& context) const {
  if (!tripIsCurrent(trip_, config_.window, context.now_s)) return {};
  return route::bandPart(trip_, context);
}

FetchError errorForStatus(int status) {
  if (status == 401 || status == 403) return FetchError::kKey;
  if (status == 429) return FetchError::kQuota;
  if (status == 400 || status == 404) return FetchError::kPlaces;
  return FetchError::kNetwork;
}

RouteSource::RouteSource(Config config, Source& api) : config_(std::move(config)), api_(api) {}

core::Schedule RouteSource::schedule() const {
  core::Schedule s;
  s.interval_s = intervalSeconds(config_.window);
  // Seconds 46-59: the answer takes up to ~10 s and so never meets the
  // departures, which fetch in seconds 20-45.
  s.offset_s = 46;
  s.retry_s = 60;
  s.spread_s = 13;
  s.window = config_.window;
  s.after_window = true;
  return s;
}

SetupMessage RouteSource::setupMessage(ui::Language language) const {
  const Label what = api_.configured() ? Label::kPlacesMissing : Label::kKeyMissing;
  return {label(language, what), ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

Problem RouteSource::problem(ui::Language language) const {
  switch (error_) {
    case FetchError::kKey:
      return {label(language, Label::kCheckKey), ui::text(language, ui::Text::kCheckOnSettingsPage),
              true};
    case FetchError::kQuota:
      return {label(language, Label::kQuota), "", false};
    case FetchError::kPlaces:
      return {label(language, Label::kNoRoute), ui::text(language, ui::Text::kCheckOnSettingsPage),
              true};
    case FetchError::kNetwork:
    case FetchError::kNone:
      break;
  }
  return {};
}

bool RouteSource::fetch(int64_t wall_s) {
  const bool traffic = core::inWindow(config_.window, wall_s);
  JsonDocument doc(core::jsonAllocator());
  if (!api_.fetchRoutes(config_, traffic, doc)) {
    error_ = api_.lastError();
    return false;
  }
  Trip trip;
  if (!buildTrip(doc.as<JsonObjectConst>(), traffic ? config_.alternatives : 0, trip_, wall_s,
                 trip)) {
    error_ = FetchError::kPlaces;
    return false;
  }
  trip_ = std::move(trip);
  error_ = FetchError::kNone;
  return true;
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues) {
  Config config = parseConfig(section, issues);
  if (api == nullptr) return nullptr;
  return std::make_unique<RouteSource>(std::move(config), *api);
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<RouteColumnView>(static_cast<const RouteSource&>(source), step);
}

}  // namespace widgets::route
