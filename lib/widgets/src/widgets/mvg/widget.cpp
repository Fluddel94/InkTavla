#include "widgets/mvg/widget.h"

#include <algorithm>
#include <cstdio>
#include <utility>

#include "core/psram.h"
#include "core/time.h"
#include "widgets/mvg/column_view.h"
#include "widgets/mvg/departures.h"
#include "widgets/mvg/sections.h"
#include "widgets/mvg/texts.h"

namespace widgets::mvg {

namespace {

std::string clockText(int64_t utc) {
  core::LocalTime t;
  char buffer[8] = "--:--";
  if (core::toLocalTime(utc, t))
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d", t.hour, t.minute);
  return buffer;
}

}  // namespace

Part bandPart(const std::vector<Section>& sections, const BandContext& context) {
  Part part;
  part.rank = 20;
  const int64_t now_s = context.now_s;
  // The next departures of each section (direction, station) for itself;
  // of the cancelled ones within the hour the earliest.
  const Departure* first = nullptr;
  const Section* section = nullptr;
  for (const Section& s : sections) {
    std::vector<const Departure*> next;
    for (const Departure& d : s.departures) {
      if (d.planned >= now_s) next.push_back(&d);
    }
    std::stable_sort(next.begin(), next.end(), [](const Departure* a, const Departure* b) {
      return a->planned < b->planned;
    });
    if (next.size() > static_cast<size_t>(kCancellationDepartures)) {
      next.resize(kCancellationDepartures);
    }
    for (const Departure* d : next) {
      if (!d->cancelled || d->planned > now_s + kCancellationAheadS) continue;
      if (first == nullptr || d->planned < first->planned) {
        first = d;
        section = &s;
      }
    }
  }
  if (first == nullptr) return part;
  const std::string time = clockText(first->planned);
  const bool de = context.language == ui::Language::kGerman;
  // The next departure of the same line to the same destination.
  const Departure* next = nullptr;
  for (const Departure& d : section->departures) {
    if (d.cancelled || d.planned <= first->planned || d.line != first->line ||
        d.destination != first->destination) {
      continue;
    }
    if (next == nullptr || d.planned < next->planned) next = &d;
  }
  // "Der Bus 56", "Die Tram 19", "Die S3"; English "Tram 19", "The S3".
  const std::string line = lineName(first->line, first->transport, first->replacement);
  const bool male = first->bus;  // der Bus, der SEV
  const bool kind = line != first->line;
  part.shorter =
      de ? line + " um\u00a0" + time + " fällt aus." : line + " at\u00a0" + time + " cancelled.";
  const std::string main = de ? (male ? "Der " : "Die ") + line + " um\u00a0" + time + " nach " +
                                    first->destination + " fällt aus"
                              : (kind ? "" : "The ") + line + " at\u00a0" + time + " to " +
                                    first->destination + " is cancelled";
  if (next != nullptr) {
    part.longer = main +
                  (de ? (male ? ", der nächste fährt um\u00a0" : ", die nächste fährt um\u00a0")
                      : ", the next one leaves at\u00a0") +
                  clockText(next->planned) + ".";
  }
  part.text = main + ".";
  return part;
}

Part MvgSource::bandPart(const BandContext& context) const {
  return mvg::bandPart(sections_, context);
}

BandName MvgSource::bandName(ui::Language language) const {
  if (language == ui::Language::kGerman) {
    return {"Die Abfahrten lassen sich gerade nicht abrufen",
            "Die Abfahrten lassen sich nicht abrufen – bitte die Einstellungen prüfen",
            "Abfahrten"};
  }
  return {"The departures cannot be loaded right now",
          "The departures cannot be loaded – please check the settings", "departures"};
}

MvgSource::MvgSource(Config config, Source& api) : config_(std::move(config)), api_(api) {}

SetupMessage MvgSource::setupMessage(ui::Language language) const {
  return {label(language, Label::kStationMissing),
          ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

const std::string& MvgSource::stationName() const {
  return config_.name.empty() ? station_name_ : config_.name;
}

bool MvgSource::fetch(int64_t wall_s) {
  // One request per station: the list or the sections of the widget's
  // station, then a section with a station of its own (two requests a minute
  // for two stations). If one fails, the old data stays.
  std::vector<Section> sections(config_.sections.empty() ? 1 : config_.sections.size());
  std::vector<std::string> done;
  const size_t count = config_.sections.empty() ? 1 : config_.sections.size();
  for (size_t i = 0; i < count; i++) {
    const std::string& station =
        config_.sections.empty() ? config_.station : config_.sectionStation(i);
    if (std::find(done.begin(), done.end(), station) != done.end()) continue;
    done.push_back(station);
    Config part = config_;
    part.station = station;
    std::vector<size_t> index;  // configured position of every section of part
    if (!config_.sections.empty()) {
      part.sections.clear();
      for (size_t j = 0; j < config_.sections.size(); j++) {
        if (config_.sectionStation(j) != station) continue;
        part.sections.push_back(config_.sections[j]);
        index.push_back(j);
      }
    }
    JsonDocument doc(core::jsonAllocator());  // large: PSRAM on the device
    if (!api_.fetchDepartures(part, doc)) return false;
    if (!doc.is<JsonArrayConst>()) return false;  // not a departures response
    std::vector<Section> result = departureSections(doc, part, kMaxDepartures);
    if (index.empty()) {
      sections = std::move(result);
    } else {
      for (size_t j = 0; j < index.size() && j < result.size(); j++) {
        sections[index[j]] = std::move(result[j]);
      }
    }
  }
  // Two stations: every section title gets the location pin.
  if (config_.hasOwnStations()) {
    for (Section& s : sections) s.own_station = true;
  }
  sections_ = std::move(sections);
  // The station name once, after the departures (a failure here is not a
  // failure of the update). After a failure it is tried again after 1, 2,
  // 4 ... minutes, at most every hour (G12), not with every update.
  if (config_.name.empty() && station_name_.empty() && !config_.station.empty() &&
      wall_s >= next_name_try_s_) {
    if (!api_.fetchStationName(config_.station, station_name_)) {
      next_name_try_s_ = wall_s + name_retry_s_;
      name_retry_s_ = std::min<int64_t>(name_retry_s_ * 2, 3600);
    }
  }
  return true;
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues) {
  Config config = parseConfig(section, issues);
  if (api == nullptr) return nullptr;
  return std::make_unique<MvgSource>(std::move(config), *api);
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<DeparturesColumnView>(static_cast<const MvgSource&>(source), step);
}

}  // namespace widgets::mvg
