#pragma once

// The MVG departures widget: a data source that fetches the departures of
// one station (or one per section: "two stations") once a minute and a view
// that shows them as one list or in two named sections, with the disruption
// messages of the shown departures above them.

#include <ArduinoJson.h>

#include <memory>
#include <string>
#include <vector>

#include "ui/layout.h"
#include "widgets/mvg/config.h"
#include "widgets/mvg/departure.h"
#include "widgets/widget.h"

namespace widgets::mvg {

// Where the departures response comes from: the MVG API on the device, saved
// responses in tests.
class Source {
 public:
  virtual ~Source() = default;
  // Reads the departures response for config.station into doc
  // (filtered, see readDepartures()). False if the request failed.
  virtual bool fetchDepartures(const Config& config, JsonDocument& doc) = 0;
  // Name of the station for the title (when the configuration has none).
  virtual bool fetchStationName(const std::string& station, std::string& name) {
    (void)station;
    (void)name;
    return false;
  }
};

// Cancellations in the band: only among the next departures, up to this
// long ahead.
inline constexpr int kCancellationDepartures = 2;
inline constexpr int64_t kCancellationAheadS = 3600;

// The part of the band's sentence (rank 20; BT1): "Die S2 um 07:54 nach
// Dachau fällt aus." (lines named by lineName(): "Die Tram 19 …", "Der Bus 56
// …"; English "The S2 …", "Tram 19 …") if one of the next kCancellationDepartures departures of a
// section (from now on; each direction or station for itself, these are
// always among the rows the column draws) is cancelled and leaves within
// kCancellationAheadS; the earliest such one. Shorter "S2 um 07:54 fällt
// aus.", longer with the next departure of the same line to the same
// destination ("…, die nächste fährt um 08:14.", 2026-11-24; bus "der
// nächste").
Part bandPart(const std::vector<Section>& sections, const BandContext& context);

// Data source: the departures of the configured station, split into the
// configured sections.
class MvgSource : public DataSource {
 public:
  // At most this many departures are kept per section (list: 10 rows).
  static constexpr size_t kMaxDepartures = 10;

  // api must outlive the source.
  MvgSource(Config config, Source& api);

  const char* id() const override { return "mvg"; }
  SetupMessage setupMessage(ui::Language language) const override;

  bool fetches() const override { return true; }
  // Once a minute at a second between 20 and 45, chosen at random per
  // start (principle 13: not all devices ask the MVG in the same second;
  // ends before the redraw at second 1 even with the 10-s timeout of
  // core/http.h); retries after 10 s, doubling up to a minute. The data is drawn with the redraw at
  // second 1, not at once (no second panel refresh within a minute).
  core::Schedule schedule() const override { return {60, kFetchSecond, 10, kFetchSpread}; }
  bool drawsAtOnce() const override { return false; }
  static constexpr int32_t kFetchSecond = 20;
  static constexpr uint32_t kFetchSpread = 25;
  bool isSetUp() const override { return config_.hasStation(); }
  bool fetch(int64_t wall_s) override;
  Part bandPart(const BandContext& context) const override;
  BandName bandName(ui::Language language) const override;

  const Config& config() const { return config_; }
  const std::vector<Section>& sections() const { return sections_; }
  // Name of the station: from the configuration, else from the API; "" if
  // neither is known (yet).
  const std::string& stationName() const;

 private:
  Config config_;
  Source& api_;
  std::vector<Section> sections_;
  std::string station_name_;     // from the API if the configuration has no name
  int64_t next_name_try_s_ = 0;  // after a failed name request: not before
  int64_t name_retry_s_ = 60;    // doubles up to an hour
};

// For the list of widgets (generated_widgets.cpp, from widget.json): reads
// the widget's section of the configuration (reporting problems) and makes
// the source, nullptr without an API; makes a view of that source.
std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::mvg
