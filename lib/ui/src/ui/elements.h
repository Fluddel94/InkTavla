#pragma once

// Building blocks shared by all widgets ("Briefing" design, 2026-10-21):
// columns without frames, titles in spaced capitals without a rule.

#include <string>
#include <string_view>
#include <vector>

#include "ui/canvas.h"
#include "ui/font.h"

namespace ui {

struct Icon;  // ui/icons.h

// --- Symbols ----------------------------------------------------------------

// Warning sign: filled triangle with a white exclamation mark, standing on
// the baseline. Returns its width.
int drawWarningSign(Canvas& canvas, int x, int baseline, int height, Color color = Color::kBlack);

// Width of a warning sign of the given height.
int warningSignWidth(int height);

// Wi-Fi symbol (two arcs and a dot) in a size x size square at (x, y);
// struck through when not connected.
void drawWifiSymbol(Canvas& canvas, int x, int y, int size, bool connected = true);

// Shapes of generated line symbols (work for any network).
enum class SymbolShape {
  kBox,    // filled box with slightly rounded corners, white label (tram)
  kRect,   // filled box with square corners, white label (U-Bahn)
  kPill,   // filled, fully rounded ends, white label (S-Bahn)
  kFrame,  // square frame, black label (buses, regional trains)
};

// Thickness of the frame of kFrame.
inline constexpr int kSymbolFrame = 2;

// Generated line symbol with the label centred in it.
void drawLineSymbol(Canvas& canvas, const Font& font, int x, int y, int width, int height,
                    std::string_view label, SymbolShape shape);

// --- Titles and messages ---------------------------------------------------------

// Arrow in front of a title for a direction ("IN DIE STADT") at x, for a
// title with its baseline at `baseline`; returns the x where the title
// starts.
int drawTitleArrow(Canvas& canvas, int x, int baseline);

// Column or section title with its baseline at `baseline`: optional icon
// (16 x 16 px, e.g. kStationIcon; a widget may bring its own), the title
// in spaced capitals (Bold 15, +2 px) from x0 and an optional note on the
// right ending at x1 (Medium 15, e.g. "KW 43", "4 min zu Fuß"). A note that
// would touch the title is left out, unless keep_note (a credit the terms of
// a data source require): then the title is shortened instead. With alert the note is shown in a
// small black badge with a warning sign instead (age hint "Stand 14:32");
// then the title is shortened if needed. Returns the x after the title.
int drawColumnTitle(Canvas& canvas, int x0, int x1, int baseline, std::string_view title,
                    std::string_view note = {}, const Icon* icon = nullptr, bool alert = false,
                    bool keep_note = false);

// Baseline of the first column title (y 234 on the screen, columns start at
// y 205).
inline constexpr int kColumnTitleBaseline = 29;

// Message in a column (no data, settings missing), below the title: warning
// sign (unless `warning` is false, e.g. while loading), message (Medium 20)
// and detail (Medium 15), centred, both wrapped to the column width.
void drawColumnMessage(Canvas& canvas, std::string_view message, std::string_view detail = {},
                       bool warning = true);

// --- Disruption text of departure lists ---------------------------------------

// Below the title of a departure list: a warning sign (18 px) and the text
// (Medium 17) indented after it, 20 px from line to line.
inline constexpr int kNoticeTextX = 24;
inline constexpr int kNoticeLineStep = 20;
// The first line this far below the title above; from the last line to the
// rows of one list (as below a title) and to the next section title.
inline constexpr int kNoticeFirstStep = 24;
inline constexpr int kNoticeListGap = 2;
inline constexpr int kNoticeTitleGap = 28;

// Wraps text (hyphenating long words) into at most max_lines lines of width
// and puts `more` ("+2", may be empty) at the end of the last line, on a line
// of its own if there is a line left, or by shortening the last line. A text
// that has to be cut ends with "…" after the last letter that fits. *complete
// (if given) is false if the text had to be cut.
std::vector<std::string> wrapNotice(std::string_view text, std::string_view more, int width,
                                    int max_lines, bool* complete = nullptr);

// The lines a message is reported for, in front of its text: "S2, S3: ".
// Only as many as fit in a third of width (at least the first), so that a
// message for many trains still shows its text; a shortened list ends with
// " …" ("ICE 512, ICE 618 …: "). Empty for no lines.
std::string noticePrefix(const std::vector<std::string>& lines, int width);

// Draws the warning sign and the lines, the first with its baseline at
// `first`; returns the baseline of the last line.
int drawNoticeLines(Canvas& canvas, const std::vector<std::string>& lines, int first);

}  // namespace ui
