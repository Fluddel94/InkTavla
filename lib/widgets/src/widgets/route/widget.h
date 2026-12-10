#pragma once

// The route widget ("Route", R1/R2, 2026-12-04): the travel time by
// car from a start to a goal with the traffic of now, TomTom's suggested
// route with its jams on a small map and up to two alternatives. Outside the
// time window the fastest route on free roads (R5, 2026-12-10). Data from
// the TomTom Routing API (each user with an own key, core/secrets.h).

#include <ArduinoJson.h>

#include <cstdint>
#include <memory>

#include "ui/layout.h"
#include "widgets/route/config.h"
#include "widgets/route/trip.h"
#include "widgets/widget.h"

namespace widgets::route {

enum class FetchError : uint8_t {
  kNone,
  kNetwork,  // no connection, timeout, server error: tried again
  kKey,      // key rejected (401/403): wrong, or Routing not enabled for it
  kQuota,    // 429: requests used up (month or per second)
  kPlaces,   // 400/404 or an answer without route: start or goal unusable
};

FetchError errorForStatus(int status);

// Where the routes come from: the TomTom API on the device, saved answers in
// tests.
class Source {
 public:
  virtual ~Source() = default;
  // True if a key is set.
  virtual bool configured() const = 0;
  // Reads the answer for start and goal into doc (filtered with
  // responseFilter()), with the traffic of now or on free roads (no
  // alternatives). False if the request failed.
  virtual bool fetchRoutes(const Config& config, bool traffic, JsonDocument& doc) = 0;
  virtual FetchError lastError() const { return FetchError::kNetwork; }
};

// Traffic in the band (R4, 2026-12-05): said from this delay of TomTom's
// route (trafficDelayInSeconds, all its jams together) or when TomTom
// reports a closure on it. No sentence about faster alternatives: TomTom
// already picks the fastest route with the traffic of now (in the test week
// an alternative was at most 1.8 min faster).
inline constexpr int kTrafficMinDelayS = 300;

// The part of the band's sentence (rank 30; BT1): the jam of TomTom's route
// (trip.routes[0]): "9 Minuten Stau auf der A99." (one road; on several "9
// Minuten Stau, vor allem auf der A99." with the road of the largest jam;
// without a road that fits the sentence "9 Minuten Stau unterwegs."), usual
// "9 min Stau auf der A99.", shorter "A99: 9 min Stau." (none without the
// road: on a full day the jam rather goes, BT1). A closure on the route: "Sperrung auf der A99, 9
// Minuten Stau." (the jam only from kTrafficMinDelayS), "Sperrung auf der A99.", "A99 gesperrt.",
// "Sperrung.". Nothing below kTrafficMinDelayS and without closure. English "A 9-minute delay on
// the A99." ... "A99: 9 min delay.", "Road closed on the A99." ... "Road closed.".
Part bandPart(const Trip& trip, const BandContext& context);

// True if column and band may show the trip as the traffic of now: now and
// its update lie in the time window, and the update is of today (or younger
// than two intervals, for a window that runs through midnight, "always").
// Else yesterday's jams would show when the window opens.
bool tripIsCurrent(const Trip& trip, const core::TimeWindow& window, int64_t now_s);

class RouteSource : public DataSource {
 public:
  // api must outlive the source.
  RouteSource(Config config, Source& api);

  const char* id() const override { return "route"; }
  SetupMessage setupMessage(ui::Language language) const override;
  Problem problem(ui::Language language) const override;
  Part bandPart(const BandContext& context) const override;

  bool fetches() const override { return true; }
  // Every 2 minutes in the window (3 if it is (nearly) the whole day) and
  // once right after it closes, at a random second 46-59 (spread; the
  // departures fetch in seconds 20-45), retries after a minute.
  core::Schedule schedule() const override;
  bool isSetUp() const override { return api_.configured() && config_.from.set && config_.to.set; }
  // With the traffic of now in the window; outside it (right after the
  // window, at the start, on KEY1 or a new connection) the fastest route on
  // free roads without alternatives (R5).
  bool fetch(int64_t wall_s) override;
  // New times are shown with the next minute, like the departures.
  bool drawsAtOnce() const override { return false; }
  // The answer (85-100 KB over HTTPS) takes 5-10 s: "slow fetch" only above.
  int64_t slowFetchMs() const override { return kSlowFetchMs; }
  static constexpr int64_t kSlowFetchMs = 15000;

  const Config& config() const { return config_; }
  const Trip& trip() const { return trip_; }
  FetchError lastError() const { return error_; }

 private:
  Config config_;
  Source& api_;
  Trip trip_;
  FetchError error_ = FetchError::kNone;
};

// For the list of widgets (generated_widgets.cpp, from widget.json): reads
// the widget's section of the configuration (reporting problems) and makes
// the source, nullptr without an API; makes a view of that source.
std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::route
