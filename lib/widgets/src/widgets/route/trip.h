#pragma once

// The routes of one TomTom answer as the widget shows them (R1, 2026-12-04):
// TomTom's suggestion and up to two alternatives, each with its travel
// time, delay, a name ("A99"), a simplified shape and the jams along it.
//
// Rules from the test week 02-04.12.2026 (Notizen, "Auswertung"):
// - The first route is always TomTom's suggestion (its "reference route"),
//   even when an alternative is up to ~2 min faster; the alternatives
//   follow by travel time.
// - An alternative with >= 80 % of its course on another shown route is
//   dropped (the same corridor twice).
// - Jams: sections with at least 2 min delay; full when TomTom marks a jam
//   of magnitude >= 2, else hollow. Road works and other events without
//   delay are never shown.
// - Names: the longest numbered road (motorway > federal road > other
//   number > street name) of the route's own part (not driven by the
//   others), at least 1 km; else the side of the straight line start-goal
//   ("Nord"). Equal names get the side added. A route keeps its name from
//   the last update while >= 80 % of it is the same and the name stays
//   unique (no flicker when the other routes change).
// Nothing of it is stored outside RAM (TomTom terms, clause 11.4).

#include <ArduinoJson.h>

#include <cstdint>
#include <string>
#include <vector>

namespace widgets::route {

// Side of the straight line from start to goal.
enum class Side : int8_t { kNone = -1, kEast, kNorth, kWest, kSouth };

// Point of a simplified shape in metres (x east, y north of the start of the
// first route) and its distance along the route.
struct ShapePoint {
  float x = 0;
  float y = 0;
  float along_m = 0;
};

struct Jam {
  float from_m = 0;  // along the route
  float to_m = 0;
  int delay_s = 0;
  bool full = false;  // jam (filled); false: slow traffic (hollow)
  std::string road;   // road it is on ("A99", "Leopoldstraße"), "" if unknown (R4)
};

struct Route {
  std::string road;  // e.g. "A99", empty if only the side names it
  Side side = Side::kNone;
  bool with_side = false;  // name is road + side ("B2R Nord")
  int travel_s = 0;
  int delay_s = 0;       // TomTom's traffic delay, included in travel_s
  int no_traffic_s = 0;  // travel time with free roads
  int length_m = 0;
  std::vector<ShapePoint> shape;
  std::vector<Jam> jams;
  // TomTom reports a road closure on the route itself (R4; TomTom usually
  // drives around closures, so only when there is no way around), and the
  // road it is on ("" if unknown).
  bool closure = false;
  std::string closure_road;
};

struct Trip {
  std::vector<Route> routes;  // [0] TomTom's suggestion
  int64_t fetched_s = 0;      // Unix time of the answer
};

// Shown jams need at least this delay.
inline constexpr int kJamMinDelayS = 120;
// Shapes are simplified to this tolerance (metres) and at most this many
// points.
inline constexpr double kSimplifyM = 40;
inline constexpr size_t kMaxShapePoints = 150;
// Two routes are the same corridor if this share of one lies near the other.
inline constexpr double kSameShare = 0.8;
inline constexpr double kNearM = 30;

// Filter for core::fetchJsonStream(): only the fields used below.
const JsonDocument& responseFilter();

// Builds the trip from a TomTom calculateRoute answer (filtered). previous
// is the trip of the last update (for stable names; may be empty).
// alternatives: how many to keep (0..2). False if the answer has no route.
bool buildTrip(JsonObjectConst answer, int alternatives, const Trip& previous, int64_t wall_s,
               Trip& out);

// Share (0..1) of route a that lies within kNearM of route b.
double sameShare(const Route& a, const Route& b);

}  // namespace widgets::route
