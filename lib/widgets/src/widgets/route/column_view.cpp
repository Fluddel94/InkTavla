#include "widgets/route/column_view.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "core/scheduler.h"
#include "core/time.h"
#include "ui/elements.h"
#include "ui/fonts.h"
#include "ui/icons.h"
#include "ui/text.h"
#include "widgets/route/texts.h"

namespace widgets::route {

namespace {

namespace f = ui::fonts;
using ui::Color;
using ui::PointF;

// Layout (pixels in the column, 260 high).
// Widest text block on the left; the map starts kTextGap right of the text
// actually drawn.
constexpr int kLeftM = 128;
constexpr int kLeftL = 150;
constexpr int kTextGap = 7;
constexpr int kNameBaseline = 64;
constexpr int kTimeBaseline = 108;
constexpr int kJamBaseline = 139;
constexpr int kArrivalBaseline = 166;
constexpr int kArrivalNoJamBaseline = 136;
constexpr int kMapTop = 38;
constexpr int kMapBottom = 188;
constexpr int kMapPadding = 11;
constexpr int kRuleY = 196;
constexpr int kHeadingBaseline = 213;
constexpr int kRowBaseline = 234;
constexpr int kRowStep = 21;
constexpr int kNextBaseline = 220;  // outside the window, at the bottom
constexpr int kNextTimeBaseline = 245;
constexpr int kMarkRadius = 8;
constexpr int kStartRadius = 6;
constexpr double kMainWidth = 3;
constexpr double kJamWidth = 9;
constexpr double kHollowInner = 5;
constexpr double kDotStep = 3;
constexpr int kMaxMinutes = 99;  // "Stau: 99min" is the widest badge

int minutes(int seconds) { return (seconds + 30) / 60; }

// Map transform: turned so that start -> goal points right (or north up),
// the same scale for x and y, centred in the box.
struct MapFit {
  double c = 1, s = 0, x0 = 0, y0 = 0;
  double min_u = 1e18, max_u = -1e18, min_v = 1e18, max_v = -1e18;
  double k = 1, ox = 0, oy = 0;

  void turn(double x, double y, double& u, double& v) const {
    x -= x0;
    y -= y0;
    u = x * c + y * s;
    v = -x * s + y * c;
  }
  PointF map(double x, double y) const {
    double u, v;
    turn(x, y, u, v);
    return {static_cast<float>(ox + (u - min_u) * k), static_cast<float>(oy + (max_v - v) * k)};
  }
};

MapFit fitMap(const std::vector<const Route*>& routes, bool north_up, int x, int y, int w, int h) {
  MapFit fit;
  const auto& main = routes[0]->shape;
  const double a =
      north_up ? 0.0 : std::atan2(main.back().y - main.front().y, main.back().x - main.front().x);
  fit.c = std::cos(a);
  fit.s = std::sin(a);
  fit.x0 = main.front().x;
  fit.y0 = main.front().y;
  for (const Route* r : routes) {
    for (const ShapePoint& p : r->shape) {
      double u, v;
      fit.turn(p.x, p.y, u, v);
      fit.min_u = std::min(fit.min_u, u);
      fit.max_u = std::max(fit.max_u, u);
      fit.min_v = std::min(fit.min_v, v);
      fit.max_v = std::max(fit.max_v, v);
    }
  }
  const double bw = std::max(1.0, fit.max_u - fit.min_u);
  const double bh = std::max(1.0, fit.max_v - fit.min_v);
  const double inner_w = w - 2 * kMapPadding, inner_h = h - 2 * kMapPadding;
  fit.k = std::min(inner_w / bw, inner_h / bh);
  fit.ox = x + kMapPadding + (inner_w - bw * fit.k) / 2;
  fit.oy = y + kMapPadding + (inner_h - bh * fit.k) / 2;
  return fit;
}

// The route on the screen, rounded (see smoothLine()).
std::vector<MapPoint> screenShape(const Route& r, const MapFit& fit) {
  std::vector<MapPoint> out;
  out.reserve(r.shape.size());
  for (const ShapePoint& p : r.shape) out.push_back({fit.map(p.x, p.y), p.along_m});
  return smoothLine(out);
}

std::vector<PointF> points(const std::vector<MapPoint>& line) {
  std::vector<PointF> out;
  out.reserve(line.size());
  for (const MapPoint& m : line) out.push_back(m.p);
  return out;
}

void dotted(ui::Canvas& canvas, const std::vector<PointF>& points) {
  double carry = 0;
  for (size_t i = 1; i < points.size(); i++) {
    const double dx = points[i].x - points[i - 1].x, dy = points[i].y - points[i - 1].y;
    const double len = std::hypot(dx, dy);
    if (len <= 0) continue;
    double p = carry;
    for (; p < len; p += kDotStep) {
      canvas.setPixel(static_cast<int>(std::lround(points[i - 1].x + dx * p / len)),
                      static_cast<int>(std::lround(points[i - 1].y + dy * p / len)), Color::kBlack);
    }
    carry = p - len;
  }
}

// In float with the root taken once: the rounded main line has eight times
// the points, and the ESP32-S3 computes float, not double, in hardware.
// (PointF holds doubles; sub-pixel precision is plenty here.)
double distanceToLine(const PointF& p, const std::vector<PointF>& line) {
  const float px = static_cast<float>(p.x), py = static_cast<float>(p.y);
  float best = 3.4e38f;
  for (size_t i = 1; i < line.size(); i++) {
    const float ax = static_cast<float>(line[i - 1].x), ay = static_cast<float>(line[i - 1].y);
    const float dx = static_cast<float>(line[i].x) - ax, dy = static_cast<float>(line[i].y) - ay;
    const float len2 = dx * dx + dy * dy;
    const float t =
        len2 > 0 ? std::clamp(((px - ax) * dx + (py - ay) * dy) / len2, 0.0f, 1.0f) : 0.0f;
    const float ex = px - (ax + t * dx), ey = py - (ay + t * dy);
    best = std::min(best, ex * ex + ey * ey);
  }
  return std::sqrt(best);
}

// Number centred in a filled circle by its visible pixels (the box around
// them), not by the advance width and a fixed baseline offset. A "1" is
// centred by its stem instead: the box from its flag to the stem would put
// the stem, which the eye reads as the digit, to the right.
void numberMark(ui::Canvas& canvas, int x, int y, int number) {
  canvas.fillCircle(x, y, kMarkRadius, Color::kBlack);
  const ui::Font& font = f::kRobotoCondensedBold15;
  const std::string text = std::to_string(number);
  int pen_x8 = 0, left = 1 << 30, right = -(1 << 30), top = 1 << 30, bottom = -(1 << 30);
  int column[64] = {};  // pixels per column, for the stem of a "1"
  for (char ch : text) {
    const ui::Glyph& g = ui::findGlyph(font, static_cast<uint8_t>(ch));
    const int gx = (pen_x8 + 4) / 8 + g.left;
    uint32_t bit = g.offset * 8;
    for (int row = 0; row < g.height; row++) {
      for (int col = 0; col < g.width; col++, bit++) {
        if (!(font.bitmaps[bit / 8] & (0x80 >> (bit % 8)))) continue;
        left = std::min(left, gx + col);
        right = std::max(right, gx + col + 1);
        top = std::min(top, g.top + row);
        bottom = std::max(bottom, g.top + row + 1);
        if (gx + col >= 0 && gx + col < 64) column[gx + col]++;
      }
    }
    pen_x8 += g.advance_x8;
  }
  if (left > right) return;
  if (text == "1") {  // the stem: the columns with the most pixels
    const int most = *std::max_element(column, column + 64);
    int l = 64, r = -1;
    for (int c = 0; c < 64; c++) {
      if (column[c] == most) l = std::min(l, c), r = std::max(r, c + 1);
    }
    // A 2 px stem cannot sit exactly in the 17 px circle: half a pixel to
    // the right, which balances the flag on the left.
    left = l - 1, right = r;
  }
  // Ink spans [left, right) and [top, bottom) relative to pen and baseline;
  // its middle goes onto the centre pixel of the circle.
  const int pen = x - (left + right - 1) / 2;
  const int baseline = y - (top + bottom - 1) / 2;
  ui::drawText(canvas, font, pen, baseline, text, Color::kWhite);
}

// Main route thick with its jams, alternatives dotted with numbered marks
// (markPoints()).
void drawMap(ui::Canvas& canvas, const Trip& trip, bool with_traffic, bool north_up, int x, int y,
             int w, int h) {
  std::vector<const Route*> routes;
  for (const Route& r : trip.routes) {
    if (r.shape.size() >= 2) routes.push_back(&r);
    if (!with_traffic) break;  // outside the window only the main route
  }
  if (routes.empty() || routes[0] != &trip.routes[0]) return;
  const MapFit fit = fitMap(routes, north_up, x, y, w, h);
  std::vector<std::vector<PointF>> alternatives;
  for (size_t i = 1; i < routes.size(); i++) {
    alternatives.push_back(points(screenShape(*routes[i], fit)));
    dotted(canvas, alternatives.back());
  }
  const std::vector<MapPoint> smooth_main = screenShape(*routes[0], fit);
  const std::vector<PointF> main = points(smooth_main);
  canvas.drawPolyline(main, kMainWidth, Color::kBlack);
  if (with_traffic) {
    for (const Jam& jam : routes[0]->jams) {
      const std::vector<PointF> q = linePart(smooth_main, jam.from_m, jam.to_m);
      if (q.size() < 2) continue;
      canvas.drawPolyline(q, kJamWidth, Color::kBlack);
      if (!jam.full) canvas.drawPolyline(q, kHollowInner, Color::kWhite);
    }
  }
  const PointF start = main.front(), goal = main.back();
  canvas.fillCircle(static_cast<int>(start.x), static_cast<int>(start.y), kStartRadius,
                    Color::kBlack);
  canvas.fillCircle(static_cast<int>(start.x), static_cast<int>(start.y), 3, Color::kWhite);
  canvas.fillRect(static_cast<int>(goal.x) - 5, static_cast<int>(goal.y) - 5, 11, 11,
                  Color::kBlack);
  const auto marks = markPoints(main, alternatives, x, y, w, h);
  for (size_t n = 0; n < marks.size(); n++) {
    if (!marks[n]) continue;
    numberMark(canvas, static_cast<int>(std::lround(marks[n]->x)),
               static_cast<int>(std::lround(marks[n]->y)), static_cast<int>(n) + 1);
  }
}

std::string clock(int64_t t) {
  core::LocalTime lt;
  if (!core::toLocalTime(t, lt)) return "";
  char buf[8];
  std::snprintf(buf, sizeof(buf), "%d:%02d", lt.hour, lt.minute);
  return buf;
}

int bigTime(ui::Canvas& canvas, int baseline, int travel_minutes, ui::Language language) {
  const int end = ui::drawText(canvas, f::kFraunces38, 0, baseline, std::to_string(travel_minutes));
  return ui::drawText(canvas, f::kRobotoCondensedMedium20, end + 4, baseline,
                      ui::text(language, ui::Text::kMinutesUnit));
}

// Returns the right edge like ui::drawText.
int badge(ui::Canvas& canvas, int baseline, const std::string& text) {
  const ui::Font& font = f::kRobotoCondensedBold17;
  const int w = ui::textWidth(font, text) + 12;
  canvas.fillRoundRect(0, baseline - 17, w, 23, 4, Color::kBlack);
  ui::drawText(canvas, font, 6, baseline, text, Color::kWhite);
  return w;
}

void heading(ui::Canvas& canvas, int width, Label text, ui::Language language) {
  canvas.dottedHLine(0, kRuleY, width, 2);
  ui::drawTrackedText(canvas, f::kRobotoCondensedBold15, 0, kHeadingBaseline,
                      ui::toUpper(label(language, text)), 16);
}

void alternativeRows(ui::Canvas& canvas, const Trip& trip, int width, ui::Language language) {
  const ui::Font& font = f::kRobotoCondensedMedium15;
  const int jam_w = ui::textWidth(font, "(" + jamText(kMaxMinutes * 60, language) + ")");
  const int time_w =
      ui::textWidth(font, "88 " + std::string(ui::text(language, ui::Text::kMinutesUnit)));
  const int jam_x = width - jam_w;
  const int time_x = jam_x - 10 - time_w;
  const int name_x = 2 * kMarkRadius + 6;
  int baseline = kRowBaseline;
  for (size_t i = 1; i < trip.routes.size(); i++) {
    const Route& r = trip.routes[i];
    numberMark(canvas, kMarkRadius, baseline - 5, static_cast<int>(i));
    ui::drawText(canvas, font, name_x, baseline,
                 ui::fitTextEllipsis(font, routeName(r, language), time_x - 10 - name_x));
    ui::drawText(
        canvas, font, time_x, baseline,
        std::to_string(minutes(r.travel_s)) + " " + ui::text(language, ui::Text::kMinutesUnit));
    if (minutes(r.delay_s) > 0) {
      ui::drawText(canvas, font, jam_x, baseline, "(" + jamText(r.delay_s, language) + ")");
    }
    baseline += kRowStep;
  }
}

// "Mi 6:00": the opening of the window, always with the weekday.
std::string nextUpdate(const core::TimeWindow& window, int64_t now_s, ui::Language language) {
  const int64_t next = core::nextInWindow(window, now_s);
  core::LocalTime at;
  if (!core::toLocalTime(next, at)) return "";
  return std::string(ui::weekdayShort(language, at.weekday)) + " " + clock(next);
}

void centred(ui::Canvas& canvas, const ui::Font& font, int left, int right, int baseline,
             const std::string& text) {
  ui::drawText(canvas, font, (left + right - ui::textWidth(font, text)) / 2, baseline, text);
}

}  // namespace

std::vector<std::optional<PointF>> markPoints(const std::vector<PointF>& main,
                                              const std::vector<std::vector<PointF>>& alternatives,
                                              int x, int y, int w, int h) {
  std::vector<std::optional<PointF>> marks(alternatives.size());
  std::vector<PointF> placed{main.front(), main.back()};
  for (size_t n = 0; n < alternatives.size(); n++) {
    const std::vector<PointF>& line = alternatives[n];
    double score = -1;
    for (size_t i = 1; i < line.size(); i++) {
      const double len = std::hypot(line[i].x - line[i - 1].x, line[i].y - line[i - 1].y);
      for (double d = 0; d < len; d += 2) {
        const PointF q{static_cast<float>(line[i - 1].x + (line[i].x - line[i - 1].x) * d / len),
                       static_cast<float>(line[i - 1].y + (line[i].y - line[i - 1].y) * d / len)};
        if (q.x < x + kMarkRadius + 1 || q.x > x + w - kMarkRadius - 1 ||
            q.y < y + kMarkRadius + 1 || q.y > y + h - kMarkRadius - 1) {
          continue;
        }
        double s = distanceToLine(q, main);
        for (const PointF& o : placed)
          s = std::min(s, std::hypot(q.x - o.x, q.y - o.y) - kMarkRadius);
        // Where routes share their way or split, the distance is zero. A
        // point that is no better already needs no further look.
        for (size_t m = 0; m < alternatives.size() && s > score; m++) {
          if (m != n) s = std::min(s, distanceToLine(q, alternatives[m]));
        }
        if (s > score) score = s, marks[n] = q;
      }
    }
    if (marks[n]) placed.push_back(*marks[n]);
  }
  return marks;
}

std::vector<MapPoint> smoothLine(const std::vector<MapPoint>& line, int passes) {
  std::vector<MapPoint> cur = line;
  for (int n = 0; n < passes && cur.size() >= 3; n++) {
    std::vector<MapPoint> next;
    next.reserve(2 * cur.size());
    next.push_back(cur.front());
    auto mix = [](const MapPoint& a, const MapPoint& b, float t) {
      return MapPoint{{a.p.x + t * (b.p.x - a.p.x), a.p.y + t * (b.p.y - a.p.y)},
                      a.along_m + t * (b.along_m - a.along_m)};
    };
    for (size_t i = 1; i < cur.size(); i++) {
      next.push_back(mix(cur[i - 1], cur[i], 0.25f));
      next.push_back(mix(cur[i - 1], cur[i], 0.75f));
    }
    next.push_back(cur.back());
    cur.swap(next);
  }
  return cur;
}

std::vector<PointF> linePart(const std::vector<MapPoint>& line, float from_m, float to_m) {
  std::vector<PointF> out;
  for (size_t i = 1; i < line.size(); i++) {
    const MapPoint& a = line[i - 1];
    const MapPoint& b = line[i];
    if (b.along_m < from_m || a.along_m > to_m) continue;
    auto at = [&](float d) {
      const float len = b.along_m - a.along_m;
      const float t = len > 0 ? (d - a.along_m) / len : 0;
      return PointF{a.p.x + t * (b.p.x - a.p.x), a.p.y + t * (b.p.y - a.p.y)};
    };
    if (out.empty()) out.push_back(at(std::max(from_m, a.along_m)));
    out.push_back(at(std::min(to_m, b.along_m)));
  }
  return out;
}

std::string routeName(const Route& route, ui::Language language) {
  static constexpr Label kSides[] = {Label::kSideEast, Label::kSideNorth, Label::kSideWest,
                                     Label::kSideSouth};
  const std::string side =
      route.side == Side::kNone ? "" : label(language, kSides[static_cast<int>(route.side)]);
  if (route.road.empty()) return side;
  if (route.with_side && !side.empty()) return route.road + " " + side;
  return route.road;
}

std::string jamText(int delay_s, ui::Language language) {
  return std::string(label(language, Label::kJam)) + " " +
         std::to_string(std::min(kMaxMinutes, minutes(delay_s))) + "min";
}

RouteColumnView::RouteColumnView(const RouteSource& source, ui::SizeStep step)
    : source_(source), step_(step) {}

std::string RouteColumnView::title(ui::Language language) const {
  const std::string& own = source_.config().title;
  return own.empty() ? label(language, Label::kTitleDefault) : own;
}

void RouteColumnView::drawTitle(ui::Canvas& canvas, ui::Language language) {
  ui::drawColumnTitle(canvas, 0, canvas.width(), ui::kColumnTitleBaseline, title(language), "",
                      &ui::kCarIcon);
}

void RouteColumnView::draw(ui::Canvas& canvas, const DrawContext& context) {
  const ui::Language language = context.language;
  const int width = canvas.width();
  // The age badge replaces the credit while the data is old.
  ui::drawColumnTitle(canvas, 0, width, ui::kColumnTitleBaseline, title(language),
                      context.note.empty() ? kAttribution : context.note, &ui::kCarIcon,
                      context.note_alert, context.note.empty());
  const Trip& trip = source_.trip();
  if (trip.routes.empty()) return;
  const Route& main = trip.routes[0];
  const core::TimeWindow& window = source_.config().window;
  const bool live = tripIsCurrent(trip, window, context.now_s);
  // The window is open, its first update is not there yet.
  const bool waiting = !live && core::inWindow(window, context.now_s);
  const int left = step_ >= ui::SizeStep::kL ? kLeftL : kLeftM;

  // The map begins kTextGap right of the widest text actually drawn: the
  // gap to the start circle (lines and marks lie further in, the padding of
  // the map counts towards the gap).
  int text_right = ui::drawText(
      canvas, f::kRobotoCondensedBold21, 0, kNameBaseline,
      ui::fitTextEllipsis(f::kRobotoCondensedBold21, routeName(main, language), left - 4));
  if (live) {
    text_right =
        std::max(text_right, bigTime(canvas, kTimeBaseline, minutes(main.travel_s), language));
    int arrival = kArrivalNoJamBaseline;
    if (minutes(main.delay_s) > 0) {
      text_right =
          std::max(text_right, badge(canvas, kJamBaseline, jamText(main.delay_s, language)));
      arrival = kArrivalBaseline;
    }
    text_right =
        std::max(text_right, ui::drawText(canvas, f::kRobotoCondensedMedium15, 0, arrival,
                                          std::string(label(language, Label::kArrival)) + " " +
                                              clock(trip.fetched_s + main.travel_s)));
  } else {
    text_right =
        std::max(text_right, bigTime(canvas, kTimeBaseline, minutes(main.no_traffic_s), language));
    text_right = std::max(
        text_right, ui::drawText(canvas, f::kRobotoCondensedMedium15, 0, kArrivalNoJamBaseline,
                                 label(language, Label::kNoTraffic)));
  }

  const bool bottom = live ? trip.routes.size() > 1 : !waiting;
  const int map_bottom = bottom ? kMapBottom : canvas.height();
  const int map_left = std::min(left, text_right + kTextGap + kStartRadius - kMapPadding);
  drawMap(canvas, trip, live, source_.config().north_up, map_left, kMapTop, width - map_left,
          map_bottom - kMapTop);

  if (live && trip.routes.size() > 1) {
    heading(canvas, width, Label::kAlternatives, language);
    alternativeRows(canvas, trip, width, language);
  } else if (!live && !waiting) {
    // Centred at the bottom of the whole column, without a rule (not
    // below the map).
    centred(canvas, f::kRobotoCondensedMedium15, 0, width, kNextBaseline,
            label(language, Label::kNextUpdate));
    centred(canvas, f::kRobotoCondensedMedium20, 0, width, kNextTimeBaseline,
            nextUpdate(source_.config().window, context.now_s, language));
  }
}

}  // namespace widgets::route
