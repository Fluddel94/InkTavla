#pragma once

// View of the route widget in a column: steps M and L.
//
//   [car] FAHRZEIT                    © TomTom
//   A99            .--------------.
//   41 min        |   map: route   |   left: name (Bold 21), travel time
//   [Stau: 6min]  |  ①  ②  jams    |   (Fraunces 38), jam badge, arrival;
//   an 8:26        '--------------'    right: map, start left, goal right
//   ............................................
//   ALTERNATIVEN
//   ① St2088          47 min   (Stau: 10min)    times and jams in fixed
//   ② B2R             54 min   (Stau: 12min)    columns
//
// The travel time contains the jam ("Stau: 6min" without a plus, decided
// 2026-12-04). The map is turned so that the start is on the left and the
// goal on the right: a nearly straight route uses the whole width, curves
// and hooks fit with the same scale for x and y. Alternatives are dotted
// with a numbered mark on a stretch of their own (markPoints()).
// Outside the time window: the fastest route on free roads (its own request)
// with its travel time ("ohne Verkehr") and at the bottom, centred in
// the column without a rule, "Nächste Abfrage:" and "Mi 6:00". The same without the
// next update while the open window has no data of its own yet
// (tripIsCurrent()).
// The lines are rounded on the screen (Chaikin, 3 passes, 2026-12-05):
// jams, ends and the numbered marks sit on the rounded line.

#include <optional>
#include <string>
#include <vector>

#include "ui/canvas.h"
#include "ui/i18n.h"
#include "ui/layout.h"
#include "widgets/route/widget.h"

namespace widgets::route {

// Credit on the right of the title (TomTom terms, clause 17.3; the full
// notice is in the documentation), like "Open-Meteo" in the weather column.
inline constexpr char kAttribution[] = "© TomTom";

// Name of a route as shown: "A99", "B2R Nord", "Süd"; "" if unknown.
std::string routeName(const Route& route, ui::Language language);

// "Stau: 6min" (at most 99).
std::string jamText(int delay_s, ui::Language language);

// A point of a route on the screen with its distance along the route.
struct MapPoint {
  ui::PointF p;
  float along_m = 0;
};

// Chaikin's corner cutting: each pass replaces every segment by its points
// at 1/4 and 3/4 (the distance along the route likewise); the first and the
// last point stay. n points become 2n per pass.
inline constexpr int kSmoothPasses = 3;
std::vector<MapPoint> smoothLine(const std::vector<MapPoint>& line, int passes = kSmoothPasses);

// The part of a line between two distances along the route, with the ends
// interpolated; empty if the line does not reach it.
std::vector<ui::PointF> linePart(const std::vector<MapPoint>& line, float from_m, float to_m);

// Centres of the numbered marks, one per alternative: the point of its line
// inside the box (x, y, w, h) that is farthest from all other lines, the
// ends and the marks before it, so a number never sits where routes share
// their way or split. Empty if the box has no room for it. Lines in pixels.
std::vector<std::optional<ui::PointF>> markPoints(
    const std::vector<ui::PointF>& main, const std::vector<std::vector<ui::PointF>>& alternatives,
    int x, int y, int w, int h);

class RouteColumnView : public View {
 public:
  RouteColumnView(const RouteSource& source, ui::SizeStep step);

  std::vector<const DataSource*> sources() const override { return {&source_}; }
  std::string title(ui::Language language) const override;
  void draw(ui::Canvas& canvas, const DrawContext& context) override;
  void drawTitle(ui::Canvas& canvas, ui::Language language) override;

 private:
  const RouteSource& source_;
  ui::SizeStep step_;
};

}  // namespace widgets::route
