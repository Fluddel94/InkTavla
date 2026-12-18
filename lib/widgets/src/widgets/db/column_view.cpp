#include "widgets/db/column_view.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

#include "core/time.h"
#include "ui/elements.h"
#include "ui/fonts.h"
#include "ui/icons.h"
#include "ui/rows.h"
#include "ui/text.h"
#include "widgets/db/texts.h"
#include "widgets/generated_widgets.h"

namespace widgets::db {

namespace {

using ui::Color;

constexpr int kRowHeight = 28;
constexpr int kSectionGap = 22;  // last row of a section to the next title
constexpr int kFirstRowTop = ui::kColumnTitleBaseline + 6;
constexpr int kSymbolHeight = 20;
constexpr int kSymbolPadding = 4;  // between the label and the frame
constexpr int kMinSymbolWidth = 36;
constexpr int kDestinationGap = 8;
constexpr int kTimeRightMargin = 30;  // right edge of the time from the column edge
constexpr int kTimeGap = 10;          // between destination and time or platform
constexpr int kDelayGap = 3;          // between time and delay
constexpr int kPlatformGap = 14;      // between platform and time
constexpr int kPlatformBox = 4;       // margin of the box of a changed platform
constexpr int kWarningHeight = 15;
constexpr int kSignGap = 6;
constexpr int kMaxShownDelay = 99;

const ui::Font& symbolFont() { return ui::fonts::kRobotoCondensedBold15; }
const ui::Font& destinationFont() { return ui::fonts::kRobotoCondensedMedium20; }
const ui::Font& timeFont() { return ui::fonts::kRobotoCondensedBold21; }
const ui::Font& delayFont() { return ui::fonts::kRobotoCondensedBold15; }
const ui::Font& platformFont() { return ui::fonts::kRobotoCondensedMedium15; }

// The widest line symbol: "FLX 1234"; on step L also night trains and TGVs
// with their numbers ("NJ 40420", "TGV 9577").
int maxSymbolWidth(ui::SizeStep step) {
  static const int width = symbolWidth("FLX 1234");
  static const int wide = std::max({width, symbolWidth("NJ 40420"), symbolWidth("TGV 9577")});
  return step == ui::SizeStep::kL ? wide : width;
}

int64_t shownTime(const Departure& d) { return d.cancelled ? d.planned : d.expected; }

// "Gl. 10", at most as wide as "Gl. 10a-d".
std::string platformText(const Departure& d, ui::Language language) {
  if (d.platform.empty()) return "";
  const std::string prefix = std::string(label(language, Label::kPlatform)) + " ";
  return ui::fitText(platformFont(), prefix + d.platform,
                     ui::textWidth(platformFont(), prefix + "10a-d"));
}

// "Kempten (Allgäu) Hbf" without the part in brackets.
std::string withoutBrackets(const std::string& text) {
  const size_t open = text.find(" (");
  const size_t close = text.find(')', open == std::string::npos ? 0 : open);
  if (open == std::string::npos || close == std::string::npos) return text;
  return text.substr(0, open) + text.substr(close + 1);
}

std::string fitDestination(const std::string& name, int width) {
  if (ui::textWidth(destinationFont(), name) <= width) return name;
  return ui::fitText(destinationFont(), withoutBrackets(name), width);
}

// "Przemysl Glowny/Warszawa Wschodnia": the destinations of all parts of
// the train, shortened evenly.
std::string fitDestinations(const Departure& d, int width) {
  if (d.branches.empty()) return fitDestination(d.destination, width);
  std::string all = d.destination;
  for (const Departure::Branch& b : d.branches) all += "/" + b.destination;
  if (ui::textWidth(destinationFont(), all) <= width) return all;
  all = withoutBrackets(d.destination);
  for (const Departure::Branch& b : d.branches) all += "/" + withoutBrackets(b.destination);
  return ui::fitEvenly(destinationFont(), all, width);
}

struct Group {
  std::string title;  // "" for one list
  std::vector<const Departure*> departures;
};

// The departures still to come, as one list or the two sections.
std::vector<Group> groups(const Board& board, const ColumnOptions& options, int64_t now_s) {
  Group list;
  Group far{label(options.language, Label::kLongDistance), {}};
  Group near{label(options.language, Label::kRegional), {}};
  for (const Departure& d : board.departures) {
    if (core::minutesUntil(now_s, shownTime(d)) < 0) continue;  // gone
    list.departures.push_back(&d);
    (d.kind == Kind::kLongDistance ? far : near).departures.push_back(&d);
  }
  if (!options.split) return {list};
  return {far, near};
}

int rowsThatFit(int height, int sections) {
  return ui::rowsThatFit(height - kFirstRowTop, kRowHeight, sections, kSectionGap + 6);
}

// A message and the lines of the shown trains it is reported for.
struct Incident {
  std::string message;
  int priority = 0;
  std::vector<std::string> lines;
};

std::vector<Incident> shownIncidents(const std::vector<Group>& groups,
                                     const std::vector<int>& rows) {
  std::vector<Incident> result;
  for (size_t g = 0; g < groups.size() && g < rows.size(); g++) {
    const size_t count = std::min<size_t>(std::max(0, rows[g]), groups[g].departures.size());
    for (size_t i = 0; i < count; i++) {
      const Departure& d = *groups[g].departures[i];
      for (const Message& m : d.messages) {
        auto it = std::find_if(result.begin(), result.end(),
                               [&](const Incident& x) { return x.message == m.text; });
        if (it == result.end()) {
          result.push_back({m.text, m.priority, {d.line}});
        } else if (std::find(it->lines.begin(), it->lines.end(), d.line) == it->lines.end()) {
          it->lines.push_back(d.line);
        }
      }
    }
  }
  // The most important first; equal ones in the order of the trains.
  std::stable_sort(result.begin(), result.end(),
                   [](const Incident& a, const Incident& b) { return a.priority < b.priority; });
  return result;
}

// True if the text names the line, spaces and case left out ("Linie RB 26"
// names the RB26), and not as the start of another one ("S11" is not the S1).
bool mentions(const std::string& text, const std::string& line) {
  const auto squeeze = [](const std::string& s) {
    std::string out;
    for (char ch : s) {
      if (ch != ' ') out += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
    }
    return out;
  };
  const std::string t = squeeze(text);
  const std::string l = squeeze(line);
  if (l.empty()) return false;
  for (size_t at = t.find(l); at != std::string::npos; at = t.find(l, at + 1)) {
    const size_t end = at + l.size();
    if (end == t.size() || !std::isdigit(static_cast<unsigned char>(t[end]))) return true;
  }
  return false;
}

bool showsSeveralLines(const std::vector<Group>& groups, const std::vector<int>& rows) {
  const std::string* first = nullptr;
  for (size_t g = 0; g < groups.size() && g < rows.size(); g++) {
    const size_t count = std::min<size_t>(std::max(0, rows[g]), groups[g].departures.size());
    for (size_t i = 0; i < count; i++) {
      const std::string& line = groups[g].departures[i]->line;
      if (first == nullptr) first = &line;
      if (line != *first) return true;
    }
  }
  return false;
}

struct IncidentPlan {
  std::vector<std::string> lines;  // empty: no message to show
  std::vector<int> rows;
};

// The text and the rows depend on each other (the rows decide which trains,
// and so which messages, are shown): the text gets the fewest lines it
// needs, at most max_lines, and a second line only if every section keeps
// at least two rows.
IncidentPlan planIncidents(int canvas_height, int width, const std::vector<Group>& groups,
                           const std::vector<int>& available, int gap, int max_lines) {
  const int n = static_cast<int>(groups.size());
  IncidentPlan plan;
  for (int lines = 1; lines <= max_lines; lines++) {
    const int height = ui::kNoticeFirstStep + ui::kNoticeLineStep * (lines - 1) + gap;
    const int fit = rowsThatFit(canvas_height - height, n);
    if (lines > 1 && fit < 2 * n) break;
    const std::vector<int> rows = ui::distributeRows(fit, available);
    const std::vector<Incident> incidents = shownIncidents(groups, rows);
    if (incidents.empty()) break;
    // "RE9: Reparatur an einer Weiche" if the shown trains are of several
    // lines, unless the message names one of them already ("S6 -
    // Bauarbeiten …", "bei den Zügen der Linie RB 26").
    const Incident& first = incidents[0];
    std::string text;
    const bool named =
        std::any_of(first.lines.begin(), first.lines.end(),
                    [&](const std::string& l) { return mentions(first.message, l); });
    if (showsSeveralLines(groups, rows) && !named) text = ui::noticePrefix(first.lines, width);
    text += first.message;
    const std::string more = incidents.size() > 1 ? "+" + std::to_string(incidents.size() - 1) : "";
    bool complete = true;
    plan.lines = ui::wrapNotice(text, more, width, lines, &complete);
    plan.rows = rows;
    if (complete) break;
  }
  return plan;
}

// Columns of the rows, the same in all sections.
struct RowLayout {
  int dest_x = 0;
  int time_right = 0;
  int time_width = 0;
  int platform_x = 0;  // step L: where the platforms start; 0: none
};

void drawRow(ui::Canvas& c, const Departure& d, const RowLayout& layout, int top,
             const ColumnOptions& options) {
  const int centre = top + kRowHeight / 2;
  const int baseline = centre + 7;
  const std::string text = symbolLabel(d, options.step);
  const int max_width = maxSymbolWidth(options.step);
  const int inner = max_width - 2 * (kSymbolPadding + ui::kSymbolFrame);
  ui::drawLineSymbol(c, symbolFont(), 0, centre - kSymbolHeight / 2,
                     std::min(symbolWidth(text), max_width), kSymbolHeight,
                     ui::fitText(symbolFont(), text, inner),
                     d.kind == Kind::kSuburban ? ui::SymbolShape::kPill : ui::SymbolShape::kFrame);

  const int next =
      layout.platform_x > 0 ? layout.platform_x : layout.time_right - layout.time_width;
  int dest_right = next - kTimeGap;
  if (options.step == ui::SizeStep::kL && (d.cancelled || !d.messages.empty())) {
    // The warning sign before the platform (or the time), for a cancellation and for every
    // train whose message the notice text can show; it shortens only the
    // destination of its own row. Steps S and M have no room for it (a
    // cancellation still has its time struck through).
    const int sign_x = next - kSignGap - ui::warningSignWidth(kWarningHeight);
    ui::drawWarningSign(c, sign_x, centre + 8, kWarningHeight);
    dest_right = sign_x - kSignGap;
  }
  ui::drawText(c, destinationFont(), layout.dest_x, baseline,
               fitDestinations(d, dest_right - layout.dest_x));

  if (layout.platform_x > 0 && !d.platform.empty()) {
    const std::string platform = platformText(d, options.language);
    if (d.platform_changed) {
      const int w = ui::textWidth(platformFont(), platform);
      const int h = platformFont().cap_height + 2 * kPlatformBox;
      c.fillRoundRect(layout.platform_x - kPlatformBox,
                      baseline - platformFont().cap_height - kPlatformBox, w + 2 * kPlatformBox, h,
                      2, Color::kBlack);
      ui::drawText(c, platformFont(), layout.platform_x, baseline, platform, Color::kWhite);
    } else {
      ui::drawText(c, platformFont(), layout.platform_x, baseline, platform);
    }
  }

  const bool clock = options.time_format == TimeFormat::kClock && !d.cancelled;
  const std::string time = clockText(clock ? d.expected : d.planned);
  ui::drawText(c, timeFont(), layout.time_right, baseline, time, Color::kBlack, ui::Align::kRight);
  if (d.cancelled) {
    const int w = ui::textWidth(timeFont(), time);
    const int y = baseline - timeFont().cap_height / 2 - 1;
    c.fillRect(layout.time_right - w - 2, y, w + 4, 2, Color::kBlack);
  } else if (!clock && d.delayMinutes() > 0) {
    const std::string delay = "+" + std::to_string(std::min(d.delayMinutes(), kMaxShownDelay));
    ui::drawText(c, delayFont(), layout.time_right + kDelayGap, baseline, delay);
  }
}

}  // namespace

int symbolWidth(const std::string& label) {
  return std::max(kMinSymbolWidth,
                  ui::textWidth(symbolFont(), label) + 2 * (kSymbolPadding + ui::kSymbolFrame));
}

std::string symbolLabel(const Departure& departure, ui::SizeStep step) {
  if (departure.kind == Kind::kLongDistance && step == ui::SizeStep::kS) return departure.category;
  if (symbolWidth(departure.line) > maxSymbolWidth(step)) return departure.category;
  return departure.line;
}

int drawBoardColumn(ui::Canvas& canvas, const Board& board, const ColumnOptions& options,
                    int64_t now_s, std::vector<std::string>* incident_lines) {
  if (incident_lines != nullptr) incident_lines->clear();
  const bool age = !options.note.empty();
  ui::drawColumnTitle(canvas, 0, canvas.width(), ui::kColumnTitleBaseline, options.station,
                      age ? options.note : "", &ui::kTrainIcon, age && options.note_alert);
  const std::vector<Group> sections = groups(board, options, now_s);
  const bool list = sections.size() == 1;
  const int n = static_cast<int>(sections.size());
  std::vector<int> available;
  for (const Group& g : sections) available.push_back(static_cast<int>(g.departures.size()));

  IncidentPlan plan;
  const int gap = list ? ui::kNoticeListGap : ui::kNoticeTitleGap;
  if (options.incident_lines > 0) {
    plan = planIncidents(canvas.height(), canvas.width() - ui::kNoticeTextX, sections, available,
                         gap, options.incident_lines);
  }
  int title = ui::kColumnTitleBaseline;  // baseline the rows start below
  std::vector<int> rows;
  if (!plan.lines.empty()) {
    if (incident_lines != nullptr) *incident_lines = plan.lines;
    title =
        ui::drawNoticeLines(canvas, plan.lines, ui::kColumnTitleBaseline + ui::kNoticeFirstStep);
    title += gap;
    rows = plan.rows;
  } else {
    title += list ? 0 : kSectionGap + 6;
    rows = ui::distributeRows(rowsThatFit(canvas.height() - (title - ui::kColumnTitleBaseline), n),
                              available);
  }

  // Columns from the rows that are drawn.
  RowLayout layout;
  layout.time_right = canvas.width() - kTimeRightMargin;
  layout.time_width = ui::textWidth(timeFont(), "00:00");
  int symbols = kMinSymbolWidth;
  int platforms = 0;
  for (int s = 0; s < n; s++) {
    for (int i = 0; i < rows[s] && i < static_cast<int>(sections[s].departures.size()); i++) {
      const Departure& d = *sections[s].departures[i];
      symbols = std::max(symbols, symbolWidth(symbolLabel(d, options.step)));
      platforms =
          std::max(platforms, ui::textWidth(platformFont(), platformText(d, options.language)));
    }
  }
  layout.dest_x = std::min(symbols, maxSymbolWidth(options.step)) + kDestinationGap;
  if (options.step == ui::SizeStep::kL && platforms > 0) {
    layout.platform_x = layout.time_right - layout.time_width - kPlatformGap - platforms;
  }

  int drawn = 0;
  for (int s = 0; s < n; s++) {
    if (!list) ui::drawColumnTitle(canvas, 0, canvas.width(), title, sections[s].title);
    int top = title + 6;
    const std::vector<const Departure*>& deps = sections[s].departures;
    if (deps.empty() && rows[s] > 0) {
      ui::drawText(canvas, destinationFont(), 0, top + kRowHeight / 2 + 7,
                   label(options.language, Label::kNoDepartures));
      top += kRowHeight;
    }
    const int count = std::min(rows[s], static_cast<int>(deps.size()));
    for (int i = 0; i < count; i++) {
      drawRow(canvas, *deps[i], layout, top, options);
      top += kRowHeight;
      drawn++;
    }
    title = top + kSectionGap;
  }
  return drawn;
}

std::string BoardColumnView::title(ui::Language language) const {
  const std::string& name = source_.board().station;
  return name.empty() ? std::string(db::name(language)) : name;
}

void BoardColumnView::drawTitle(ui::Canvas& canvas, ui::Language language) {
  ui::drawColumnTitle(canvas, 0, canvas.width(), ui::kColumnTitleBaseline, title(language), "",
                      &ui::kTrainIcon);
}

void BoardColumnView::draw(ui::Canvas& canvas, const DrawContext& context) {
  ColumnOptions options;
  options.station = title(context.language);
  options.note = context.note;
  options.note_alert = context.note_alert;
  options.time_format = source_.config().time_format;
  options.language = context.language;
  options.step = step_;
  options.incident_lines = source_.config().incident_lines;
  const Config& config = source_.config();
  options.split = config.split && config.long_distance && (config.regional || config.suburban);
  drawBoardColumn(canvas, source_.board(), options, context.now_s);
}

}  // namespace widgets::db
