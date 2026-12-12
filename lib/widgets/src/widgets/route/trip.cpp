#include "widgets/route/trip.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace widgets::route {

namespace {

constexpr double kEarthM = 6371000.0;
constexpr double kPi = 3.14159265358979323846;
constexpr double kOwnMinM = 1000;  // own part of a road to name a route after it
constexpr float kSampleM = 100;    // step when comparing two routes

// Float, not double: the ESP32-S3 computes float in hardware and double in
// software, about 20 times slower (AP2: with double the comparisons below
// took 5-8 s per answer). Within ~100 km of the start a float is exact to a
// centimetre.
struct Xy {
  float x = 0;
  float y = 0;
};

struct Stretch {
  int start = 0;
  int end = 0;
  std::string name;
};

struct Raw {
  int index = 0;  // position in TomTom's answer
  std::vector<Xy> points;
  std::vector<float> along;  // metres from the start, per point
  std::vector<Stretch> stretches;
  std::vector<Jam> jams;
  std::vector<int> keep;                        // point indices kept when simplifying (jam ends)
  std::vector<std::pair<int, int>> jam_points;  // first and last point of each jam
  bool closure = false;
  std::pair<int, int> closure_points{0, 0};
  int travel_s = 0, delay_s = 0, no_traffic_s = 0, length_m = 0;
};

// Square of the distance of p to the segment a-b (no root: only compared).
float distance2ToSegment(float px, float py, float ax, float ay, float bx, float by) {
  const float dx = bx - ax, dy = by - ay;
  const float len2 = dx * dx + dy * dy;
  float t = len2 > 0 ? ((px - ax) * dx + (py - ay) * dy) / len2 : 0;
  t = std::clamp(t, 0.0f, 1.0f);
  const float ex = px - (ax + t * dx), ey = py - (ay + t * dy);
  return ex * ex + ey * ey;
}

// Whether p lies within max_m of the shape. A segment whose bounding box is
// farther away is skipped without computing the distance.
bool nearShape(float px, float py, const std::vector<ShapePoint>& shape, float max_m) {
  const float max2 = max_m * max_m;
  for (size_t i = 1; i < shape.size(); i++) {
    const ShapePoint& a = shape[i - 1];
    const ShapePoint& b = shape[i];
    if (px < std::min(a.x, b.x) - max_m || px > std::max(a.x, b.x) + max_m ||
        py < std::min(a.y, b.y) - max_m || py > std::max(a.y, b.y) + max_m) {
      continue;
    }
    if (distance2ToSegment(px, py, a.x, a.y, b.x, b.y) <= max2) return true;
  }
  return false;
}

// Douglas-Peucker on the points; indices in keep (jam ends) always stay.
std::vector<int> simplify(const std::vector<Xy>& p, const std::vector<int>& keep, float tolerance) {
  const int n = static_cast<int>(p.size());
  std::vector<bool> mark(n, false);
  if (n == 0) return {};
  mark[0] = mark[n - 1] = true;
  for (int k : keep) {
    if (k >= 0 && k < n) mark[k] = true;
  }
  // Split at the kept points first, then simplify each part.
  std::vector<std::pair<int, int>> stack;
  int last = 0;
  for (int i = 1; i < n; i++) {
    if (mark[i]) {
      stack.push_back({last, i});
      last = i;
    }
  }
  while (!stack.empty()) {
    const auto [a, b] = stack.back();
    stack.pop_back();
    float best = 0;
    int index = -1;
    for (int i = a + 1; i < b; i++) {
      const float d = distance2ToSegment(p[i].x, p[i].y, p[a].x, p[a].y, p[b].x, p[b].y);
      if (d > best) best = d, index = i;
    }
    if (index >= 0 && best > tolerance * tolerance) {
      mark[index] = true;
      stack.push_back({a, index});
      stack.push_back({index, b});
    }
  }
  std::vector<int> out;
  for (int i = 0; i < n; i++) {
    if (mark[i]) out.push_back(i);
  }
  return out;
}

std::string stretchName(JsonObjectConst section) {
  // Road numbers come sorted by display priority; European numbers ("E52")
  // only if there is nothing else.
  std::string first;
  for (JsonObjectConst number : section["roadNumbers"].as<JsonArrayConst>()) {
    const char* text = number["text"];
    if (text == nullptr || *text == '\0') continue;
    if (first.empty()) first = text;
    if (!(text[0] == 'E' && text[1] >= '0' && text[1] <= '9')) return text;
  }
  if (!first.empty()) return first;
  const char* street = section["streetName"]["text"];
  return street == nullptr ? "" : street;
}

// Motorway < federal road < other number < street name.
int rank(const std::string& name) {
  auto digitAfter = [&](size_t letters) {
    return name.size() > letters && name[letters] >= '0' && name[letters] <= '9';
  };
  if (name[0] == 'A' && digitAfter(1)) return 0;
  if (name[0] == 'B' && digitAfter(1)) return 1;
  for (size_t letters = 1; letters <= 3 && letters < name.size(); letters++) {
    bool upper = true;
    for (size_t i = 0; i < letters; i++) upper = upper && name[i] >= 'A' && name[i] <= 'Z';
    if (upper && digitAfter(letters)) return 2;
  }
  return 3;
}

Side sideOf(const std::vector<Xy>& own, const Xy& start, const Xy& goal) {
  if (own.empty()) return Side::kNone;
  double mx = 0, my = 0;
  for (const Xy& p : own) mx += p.x, my += p.y;
  mx /= own.size();
  my /= own.size();
  const double vx = goal.x - start.x, vy = goal.y - start.y;
  const double wx = mx - start.x, wy = my - start.y;
  const double len2 = vx * vx + vy * vy;
  const double t = len2 > 0 ? (wx * vx + wy * vy) / len2 : 0;
  const double qx = wx - t * vx, qy = wy - t * vy;  // across the line
  if (std::hypot(qx, qy) < 1) return Side::kNone;
  double angle = std::atan2(qy, qx) * 180 / kPi;
  if (angle < 0) angle += 360;
  return static_cast<Side>(static_cast<int>(std::fmod(angle + 45, 360) / 90));
}

// Name of the stretch that covers most of the points a..b ("" if none; a
// single point counts for the stretch it lies on).
std::string roadAt(const std::vector<Stretch>& stretches, int a, int b) {
  std::string name;
  int best = 0;
  for (const Stretch& s : stretches) {
    const int covered =
        a == b ? (s.start <= a && a <= s.end ? 1 : 0) : std::min(b, s.end) - std::max(a, s.start);
    if (covered > best) {
      best = covered;
      name = s.name;
    }
  }
  return name;
}

std::string nameKey(const Route& r) {
  std::string key = r.road;
  if (r.road.empty() || r.with_side) key += "|" + std::to_string(static_cast<int>(r.side));
  return key;
}

}  // namespace

const JsonDocument& responseFilter() {
  static JsonDocument filter = [] {
    JsonDocument f;
    JsonObject route = f["routes"][0].to<JsonObject>();
    JsonObject summary = route["summary"].to<JsonObject>();
    summary["lengthInMeters"] = true;
    summary["travelTimeInSeconds"] = true;
    summary["trafficDelayInSeconds"] = true;
    summary["noTrafficTravelTimeInSeconds"] = true;
    JsonObject point = route["legs"][0]["points"][0].to<JsonObject>();
    point["latitude"] = true;
    point["longitude"] = true;
    JsonObject section = route["sections"][0].to<JsonObject>();
    section["startPointIndex"] = true;
    section["endPointIndex"] = true;
    section["sectionType"] = true;
    section["simpleCategory"] = true;
    section["magnitudeOfDelay"] = true;
    section["delayInSeconds"] = true;
    section["roadNumbers"][0]["text"] = true;
    section["streetName"]["text"] = true;
    return f;
  }();
  return filter;
}

double sameShare(const Route& a, const Route& b) {
  if (a.shape.size() < 2) return 0;
  int near = 0, total = 0;
  for (size_t i = 1; i < a.shape.size(); i++) {
    const ShapePoint& p = a.shape[i - 1];
    const ShapePoint& q = a.shape[i];
    const float len = std::hypot(q.x - p.x, q.y - p.y);
    for (float d = 0; d < len; d += kSampleM) {
      const float t = d / len;
      total++;
      if (nearShape(p.x + t * (q.x - p.x), p.y + t * (q.y - p.y), b.shape, kNearM)) near++;
    }
  }
  return total == 0 ? 0 : static_cast<double>(near) / total;
}

bool buildTrip(JsonObjectConst answer, int alternatives, const Trip& previous, int64_t wall_s,
               Trip& out) {
  JsonArrayConst routes = answer["routes"].as<JsonArrayConst>();
  if (routes.size() == 0) return false;
  JsonArrayConst first_points = routes[0]["legs"][0]["points"].as<JsonArrayConst>();
  if (first_points.size() < 2) return false;
  const double lat0 = first_points[0]["latitude"].as<double>();
  const double lon0 = first_points[0]["longitude"].as<double>();
  const double kx = kEarthM * std::cos(lat0 * kPi / 180) * kPi / 180;
  const double ky = kEarthM * kPi / 180;

  std::vector<Raw> raws;
  int index = 0;
  for (JsonObjectConst r : routes) {
    Raw raw;
    raw.index = index++;
    for (JsonObjectConst leg : r["legs"].as<JsonArrayConst>()) {
      for (JsonObjectConst p : leg["points"].as<JsonArrayConst>()) {
        raw.points.push_back({static_cast<float>((p["longitude"].as<double>() - lon0) * kx),
                              static_cast<float>((p["latitude"].as<double>() - lat0) * ky)});
      }
    }
    if (raw.points.size() < 2) continue;
    raw.along.push_back(0);
    for (size_t i = 1; i < raw.points.size(); i++) {
      raw.along.push_back(raw.along.back() + std::hypot(raw.points[i].x - raw.points[i - 1].x,
                                                        raw.points[i].y - raw.points[i - 1].y));
    }
    const int last = static_cast<int>(raw.points.size()) - 1;
    for (JsonObjectConst s : r["sections"].as<JsonArrayConst>()) {
      const char* type = s["sectionType"] | "";
      const int a = std::clamp(s["startPointIndex"] | 0, 0, last);
      const int b = std::clamp(s["endPointIndex"] | 0, 0, last);
      if (std::strcmp(type, "TRAFFIC") == 0) {
        const char* category = s["simpleCategory"] | "";
        if (std::strcmp(category, "ROAD_CLOSURE") == 0 && !raw.closure) {
          raw.closure = true;
          raw.closure_points = {a, b};
        }
        const int delay = s["delayInSeconds"] | 0;
        if (delay < kJamMinDelayS || b <= a) continue;
        const int magnitude = s["magnitudeOfDelay"] | 0;
        Jam jam;
        jam.from_m = raw.along[a];
        jam.to_m = raw.along[b];
        jam.delay_s = delay;
        jam.full = std::strcmp(category, "JAM") == 0 && magnitude >= 2;
        raw.jams.push_back(jam);
        raw.jam_points.push_back({a, b});
        raw.keep.push_back(a);
        raw.keep.push_back(b);
      } else if (std::strcmp(type, "IMPORTANT_ROAD_STRETCH") == 0) {
        std::string name = stretchName(s);
        if (!name.empty() && b > a) raw.stretches.push_back({a, b, name});
      }
    }
    JsonObjectConst summary = r["summary"];
    raw.travel_s = summary["travelTimeInSeconds"] | 0;
    raw.delay_s = summary["trafficDelayInSeconds"] | 0;
    raw.no_traffic_s = summary["noTrafficTravelTimeInSeconds"] | raw.travel_s;
    raw.length_m = summary["lengthInMeters"] | 0;
    // Roads of the jams and the closure (sections may come in any order).
    for (size_t j = 0; j < raw.jams.size(); j++) {
      raw.jams[j].road = roadAt(raw.stretches, raw.jam_points[j].first, raw.jam_points[j].second);
    }
    raws.push_back(std::move(raw));
  }
  if (raws.empty() || raws[0].index != 0) return false;

  // TomTom's suggestion first, the alternatives by travel time.
  std::stable_sort(raws.begin() + 1, raws.end(),
                   [](const Raw& a, const Raw& b) { return a.travel_s < b.travel_s; });

  Trip trip;
  trip.fetched_s = wall_s;
  std::vector<const Raw*> used;
  for (const Raw& raw : raws) {
    Route route;
    route.travel_s = raw.travel_s;
    route.delay_s = raw.delay_s;
    route.no_traffic_s = raw.no_traffic_s;
    route.length_m = raw.length_m;
    route.jams = raw.jams;
    route.closure = raw.closure;
    if (raw.closure) {
      route.closure_road =
          roadAt(raw.stretches, raw.closure_points.first, raw.closure_points.second);
    }
    std::vector<int> kept;
    for (float tolerance = kSimplifyM;; tolerance *= 1.5f) {
      kept = simplify(raw.points, raw.keep, tolerance);
      // The jam ends always stay: with very many jams no tolerance gets below
      // the limit, so stop at one beyond any distance.
      if (kept.size() <= kMaxShapePoints || tolerance > 1e7) break;
    }
    for (int i : kept) {
      route.shape.push_back({raw.points[i].x, raw.points[i].y, raw.along[i]});
    }
    bool duplicate = false;
    for (const Route& other : trip.routes) {
      if (sameShare(route, other) >= kSameShare) duplicate = true;
    }
    if (duplicate) continue;
    if (static_cast<int>(trip.routes.size()) >= 1 + alternatives) break;
    trip.routes.push_back(std::move(route));
    used.push_back(&raw);
  }

  // Names from the own part of each route.
  const Xy start = used[0]->points.front();
  const Xy goal = used[0]->points.back();
  for (size_t i = 0; i < trip.routes.size(); i++) {
    const Raw& raw = *used[i];
    std::vector<bool> own(raw.points.size(), true);
    for (size_t k = 0; k < raw.points.size(); k++) {
      for (size_t j = 0; j < trip.routes.size() && own[k]; j++) {
        if (j != i && nearShape(raw.points[k].x, raw.points[k].y, trip.routes[j].shape, kNearM)) {
          own[k] = false;
        }
      }
    }
    std::map<std::string, double> metres;
    for (const Stretch& s : raw.stretches) {
      for (int k = s.start; k < s.end; k++) {
        if (own[k] && own[k + 1]) metres[s.name] += raw.along[k + 1] - raw.along[k];
      }
    }
    Route& route = trip.routes[i];
    int best_rank = 99;
    double best_m = 0;
    for (const auto& [name, m] : metres) {
      if (m < kOwnMinM) continue;
      const int r = rank(name);
      if (r < best_rank || (r == best_rank && m > best_m)) {
        best_rank = r, best_m = m, route.road = name;
      }
    }
    std::vector<Xy> own_points;
    for (size_t k = 0; k < raw.points.size(); k++) {
      if (own[k]) own_points.push_back(raw.points[k]);
    }
    route.side = sideOf(own_points, start, goal);
  }
  // Equal names: add the side.
  for (size_t i = 0; i < trip.routes.size(); i++) {
    for (size_t j = 0; j < trip.routes.size(); j++) {
      if (i != j && !trip.routes[i].road.empty() && trip.routes[i].road == trip.routes[j].road &&
          trip.routes[i].side != Side::kNone) {
        trip.routes[i].with_side = true;
      }
    }
  }
  // Keep the name of the same route from the last update if still unique.
  for (size_t i = 0; i < trip.routes.size(); i++) {
    Route& route = trip.routes[i];
    for (const Route& old : previous.routes) {
      if (sameShare(route, old) < kSameShare) continue;
      const std::string key = nameKey(old);
      bool taken = false;
      for (size_t j = 0; j < trip.routes.size(); j++) {
        if (j != i && nameKey(trip.routes[j]) == key) taken = true;
      }
      if (!taken) {
        route.road = old.road;
        route.side = old.side;
        route.with_side = old.with_side;
      }
      break;
    }
  }
  out = std::move(trip);
  return true;
}

}  // namespace widgets::route
