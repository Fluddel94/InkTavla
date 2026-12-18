#include "widgets/briefing/system_page.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "core/fault_counts.h"
#include "core/log_texts.h"
#include "core/time.h"
#include "ui/elements.h"
#include "ui/fonts.h"
#include "ui/i18n.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "widgets/registry.h"

namespace widgets::briefing {

namespace {

using ui::Color;
namespace fonts = ui::fonts;

// The page is always English, whatever the language of the display: the log
// is English (fixed texts of the firmware), and so is everything around it,
// so a photo or a download can be shared to get help (design decision 2026-11-07).

std::string decimal(uint64_t tenths) {
  return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

std::string kilobytes(uint32_t bytes) { return std::to_string((bytes + 512) / 1024) + " KB"; }

std::string megabytes(uint32_t bytes) {
  return decimal((static_cast<uint64_t>(bytes) * 10 + 524288) / 1048576) + " MB";
}

std::string sourceTitle(const std::string& name) {
  const WidgetType* type = findWidgetType(name);
  return type == nullptr ? name : type->name(ui::Language::kEnglish);
}

const char* stateText(core::DataState state) {
  switch (state) {
    case core::DataState::kFresh:
      return "up to date";
    case core::DataState::kStale:
      return "outdated";
    case core::DataState::kWaiting:
      return "waiting";
    case core::DataState::kNoData:
      return "no data";
    case core::DataState::kNotSetUp:
      return "not set up";
  }
  return "";
}

bool sameDay(int64_t a_s, int64_t b_s) {
  core::LocalTime a, b;
  return core::isValidUnixTime(a_s) && core::isValidUnixTime(b_s) && core::toLocalTime(a_s, a) &&
         core::toLocalTime(b_s, b) && a.year == b.year && a.month == b.month && a.day == b.day;
}

// "07:41" today, "11-06 07:41" (month-day, like the date of the download)
// on another day, "–" if unknown.
std::string clockText(int64_t wall_s, int64_t now_s, bool with_seconds = false) {
  core::LocalTime t;
  if (wall_s <= 0 || !core::toLocalTime(wall_s, t)) return "–";
  char buffer[24];
  if (sameDay(wall_s, now_s)) {
    if (with_seconds) {
      std::snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", t.hour, t.minute, t.second);
    } else {
      std::snprintf(buffer, sizeof(buffer), "%02d:%02d", t.hour, t.minute);
    }
  } else {
    std::snprintf(buffer, sizeof(buffer), "%02d-%02d %02d:%02d", t.month, t.day, t.hour, t.minute);
  }
  return buffer;
}

std::string logTime(const core::LogEntry& e, int64_t now_s) {
  if (e.wall_s == 0) return "+" + core::formatUptime(e.uptime_s);
  return clockText(e.wall_s, now_s, true);
}

// --- Parts ---------------------------------------------------------------------------

const ui::Font& kLabelFont = fonts::kRobotoCondensedMedium16;
const ui::Font& kValueFont = fonts::kRobotoCondensedBold16;
const ui::Font& kLogFont = fonts::kRobotoCondensedMedium15;
const ui::Font& kLogAreaFont = fonts::kRobotoCondensedBold15;
constexpr int kLogLineHeight = 18;
constexpr int kTitleBaseline = 36;

// Label and value on one baseline; the value starts at x + label_width.
void row(ui::Canvas& canvas, int x, int x1, int baseline, int label_width, const char* label,
         const std::string& value, bool warning = false) {
  ui::drawText(canvas, kLabelFont, x, baseline, label);
  int vx = x + label_width;
  if (warning) vx += ui::drawWarningSign(canvas, vx, baseline, kValueFont.cap_height) + 5;
  ui::drawText(canvas, kValueFont, vx, baseline, ui::fitTextEllipsis(kValueFont, value, x1 - vx));
}

struct Overview {
  std::string uptime, restart, wifi, signal, drops, clock, psram, log;
  bool restart_warning = false, wifi_warning = false, log_warning = false;
};

Overview overviewOf(const core::SystemReport& report) {
  const core::DeviceInfo& d = report.device;
  Overview o;
  o.uptime = core::formatUptime(d.uptime_s);
  o.restart = d.restart_reason;
  o.restart_warning = d.restart_unplanned;
  // Two rows, so even "-100 dBm (excellent)" fits; a warning only without
  // a connection (a weak signal is said in words).
  o.wifi = d.wifi_connected ? "connected" : "not connected";
  o.wifi_warning = !d.wifi_connected;
  if (d.wifi_connected) {
    o.signal = std::to_string(d.rssi_dbm) + " dBm (" + core::signalQuality(d.rssi_dbm) + ")";
  } else {
    o.signal = "–";
  }
  o.drops = core::faultCountText("Drops", report.wifi_drops, report.wifi_drops_24h);
  o.clock = d.time_valid ? "set (NTP)" : "not set yet";
  o.psram = megabytes(d.psram_free) + " of " + megabytes(d.psram_size) + " free";
  o.log = std::to_string(report.warnings) + (report.warnings == 1 ? " warning" : " warnings") +
          " · " + std::to_string(report.errors) + (report.errors == 1 ? " error" : " errors");
  o.log_warning = report.errors > 0;
  return o;
}

// "failing 07:30: HTTP 404 (3×)", while the source is failing.
std::string sourceFailure(const core::SourceReport& s, int64_t now_s) {
  std::string text = "failing " + clockText(s.last_failure_wall_s, now_s) + ": " + s.problem;
  if (s.failures_in_row > 1) {
    text += " (" + std::to_string(s.failures_in_row) + "×)";
  }
  return text;
}

bool sourceWarning(const core::SourceReport& s) {
  return s.state == core::DataState::kStale || s.state == core::DataState::kNoData ||
         s.failures_in_row > 0;
}

// "0.9 s · 48 KB": duration and size of the last answer.
std::string sourceCost(const core::SourceReport& s) {
  if (s.last_duration_ms == 0) return "";
  std::string text = core::secondsText(s.last_duration_ms);
  if (s.last_bytes > 0) text += " · " + kilobytes(s.last_bytes);
  return text;
}

// Parts joined with " · ", dropped from the end until they fit.
std::string joinFitting(const ui::Font& font, std::vector<std::string> parts, int width) {
  while (!parts.empty()) {
    std::string text;
    for (const std::string& p : parts) {
      if (p.empty()) continue;
      if (!text.empty()) text += " · ";
      text += p;
    }
    if (ui::textWidth(font, text) <= width || parts.size() == 1) {
      return ui::fitTextEllipsis(font, text, width);
    }
    parts.pop_back();
  }
  return "";
}

// Marker of the level: nothing, a warning sign, or a white sign in a black
// square (error).
void levelMarker(ui::Canvas& canvas, int x, int baseline, core::LogLevel level) {
  const int h = kLogFont.cap_height;
  if (level == core::LogLevel::kWarning) {
    ui::drawWarningSign(canvas, x, baseline, h);
  } else if (level == core::LogLevel::kError) {
    const int side = h + 4;
    canvas.fillRect(x - 1, baseline - h - 2, side, side, Color::kBlack);
    ui::drawWarningSign(canvas, x + 1, baseline, h - 2, Color::kWhite);
  }
}

// Columns of the log: time, level, area, text (gaps of 6 px, so the longest
// texts of core/log_texts.h fit).
int logTimeWidth() { return ui::textWidth(kLogFont, "11-06 07:41") + 6; }
int logLevelWidth() { return kLogFont.cap_height + 10; }
int logAreaWidth() { return ui::textWidth(kLogAreaFont, "calendar") + 6; }

// The log lines from the baseline `top` down to `bottom`, newest first.
// A dotted line separates entries of an earlier start.
void drawLog(ui::Canvas& canvas, int x, int x1, int top, int bottom,
             const std::vector<core::LogEntry>& log, int64_t now_s) {
  const int time_w = logTimeWidth();
  const int level_w = logLevelWidth();
  const int area_w = logAreaWidth();
  int baseline = top;
  if (log.empty()) {
    ui::drawText(canvas, kLogFont, x, baseline, "No entries yet.");
    return;
  }
  for (size_t i = 0; i < log.size() && baseline <= bottom; i++) {
    const core::LogEntry& e = log[i];
    if (i > 0 && log[i - 1].boot != e.boot) {
      canvas.dottedHLine(x, baseline - kLogLineHeight + 4, x1 - x, 3);
    }
    ui::drawText(canvas, kLogFont, x, baseline, logTime(e, now_s));
    levelMarker(canvas, x + time_w, baseline, e.level);
    ui::drawText(canvas, kLogAreaFont, x + time_w + level_w, baseline,
                 ui::fitText(kLogAreaFont, e.area, area_w - 4));
    const int tx = x + time_w + level_w + area_w;
    ui::drawText(canvas, kLogFont, tx, baseline, ui::fitTextEllipsis(kLogFont, e.text, x1 - tx));
    baseline += kLogLineHeight;
  }
}

// --- Page: overview and sources on the left, log on the right -------------------------

constexpr int kLeftWidth = 270;  // width of the left column
constexpr int kColumnGap = 26;
constexpr int kLogTop = kTitleBaseline + 26;  // baseline of the newest line
constexpr int kLabel = 78;                    // width of the labels on the left
const ui::Font& kFaultFont = fonts::kRobotoCondensedMedium15;
constexpr int kOverviewTop = kTitleBaseline + 28;  // baseline of the first row
constexpr int kOverviewRows = 10;
constexpr int kOverviewRow = 20;
constexpr int kSectionGap = 28;  // last row to the title "Data sources"
constexpr int kSourcesTop = 22;  // title to the first source
constexpr int kSourceLine = 17;  // first line of a source to its second
constexpr int kSourceGap = 19;   // last line of a source to the next source
constexpr int kFailureIndent = 12;

int logLeft() { return ui::kMargin + kLeftWidth + kColumnGap; }

void drawPage(ui::Canvas& canvas, const core::SystemReport& report,
              const std::vector<core::LogEntry>& log, int64_t now_s) {
  const int x0 = ui::kMargin;
  const int left_end = x0 + kLeftWidth;
  const int lx = logLeft();
  const int x1 = ui::kScreenWidth - ui::kMargin;
  ui::drawColumnTitle(canvas, x0, left_end, kTitleBaseline, "System",
                      "InkTavla " + report.device.firmware);
  const Overview o = overviewOf(report);
  constexpr int kRow = kOverviewRow;
  int y = kOverviewTop;
  row(canvas, x0, left_end, y, kLabel, "Uptime", o.uptime);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Restart", o.restart, o.restart_warning);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Wi-Fi", o.wifi, o.wifi_warning);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Signal", o.signal);
  y += kRow;
  ui::drawText(canvas, kFaultFont, x0 + kLabel, y, o.drops);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Clock", o.clock, !report.device.time_valid);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Memory",
      kilobytes(report.device.heap_free) + " free, min. " + kilobytes(report.device.heap_min_free));
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "",
      "largest block " + kilobytes(report.device.heap_largest));
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "PSRAM", o.psram);
  y += kRow;
  row(canvas, x0, left_end, y, kLabel, "Log", o.log, o.log_warning);

  y += kSectionGap;
  ui::drawColumnTitle(canvas, x0, left_end, y, "Data sources", "fails · 24h");
  y += kSourcesTop;
  for (const core::SourceReport& s : report.sources) {
    // First line: the whole name, the state unless up to date, and the fails
    // since the start and in the last 24 hours at the right edge.
    int nx = x0;
    if (sourceWarning(s)) nx += ui::drawWarningSign(canvas, nx, y, kValueFont.cap_height) + 5;
    const std::string fails = std::to_string(s.fails) + " · " + std::to_string(s.fails_24h);
    const int fx = left_end - ui::textWidth(kFaultFont, fails);
    ui::drawText(canvas, kFaultFont, fx, y, fails);
    const std::string title = ui::fitTextEllipsis(kValueFont, sourceTitle(s.name), fx - 8 - nx);
    ui::drawText(canvas, kValueFont, nx, y, title);
    const int tx = nx + ui::textWidth(kValueFont, title) + 8;
    if (s.state != core::DataState::kFresh && tx < fx - 8) {
      ui::drawText(canvas, kLabelFont, tx, y,
                   ui::fitTextEllipsis(kLabelFont, stateText(s.state), fx - 8 - tx));
    }
    // Second line: the last answer, or the failure while it lasts, and the
    // next fetch; parts that do not fit are left out from the end.
    y += kSourceLine;
    const int ix = x0 + kFailureIndent;
    const std::string next =
        s.next_fetch_wall_s > 0 ? "next " + clockText(s.next_fetch_wall_s, now_s) : "";
    std::vector<std::string> parts;
    if (s.failures_in_row > 0) {
      parts = {sourceFailure(s, now_s), next};
    } else {
      const std::string ok =
          s.last_success_wall_s > 0 ? "ok " + clockText(s.last_success_wall_s, now_s) : "";
      parts = {ok, ok.empty() ? "" : sourceCost(s), next};
    }
    ui::drawText(canvas, kFaultFont, ix, y, joinFitting(kFaultFont, parts, left_end - ix));
    y += kSourceGap;
  }
  ui::drawText(canvas, kLabelFont, x0, ui::kScreenHeight - ui::kMarginBottom, "KEY2: back");

  canvas.dottedVLine(left_end + kColumnGap / 2, kTitleBaseline - 12,
                     ui::kScreenHeight - ui::kMarginBottom - kTitleBaseline + 12, 2);
  ui::drawColumnTitle(canvas, lx, x1, kTitleBaseline, "Log", "newest first");
  drawLog(canvas, lx, x1, kLogTop, ui::kScreenHeight - ui::kMarginBottom, log, now_s);
}

}  // namespace

size_t systemPageLogLines() {
  const int bottom = ui::kScreenHeight - ui::kMarginBottom;
  return static_cast<size_t>((bottom - kLogTop) / kLogLineHeight + 1);
}

int systemPageLogTextWidth() {
  const int text_x = logLeft() + logTimeWidth() + logLevelWidth() + logAreaWidth();
  return ui::kScreenWidth - ui::kMargin - text_x;
}

int systemPageValueWidth() { return kLeftWidth - kLabel; }

int systemPageSourceLineWidth() { return kLeftWidth - kFailureIndent; }

int systemPageSourcesBottom(size_t sources) {
  const int last_row = kOverviewTop + (kOverviewRows - 1) * kOverviewRow;
  const int first = last_row + kSectionGap + kSourcesTop;
  if (sources == 0) return first - kSourcesTop;
  // Every source has two lines.
  return first + static_cast<int>(sources) * (kSourceLine + kSourceGap) - kSourceGap;
}

void drawSystemPage(ui::Canvas& canvas, const core::SystemReport& report,
                    const std::vector<core::LogEntry>& log, int64_t now_s) {
  drawPage(canvas, report, log, now_s);
}

}  // namespace widgets::briefing
