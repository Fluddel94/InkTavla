#pragma once

// View of the DB departures widget in a column: the station title with a
// train symbol, the disruption messages of the shown trains (off, 1 or 2
// lines), then one list or two sections (long-distance, regional with the
// S-Bahn) down to the bottom of the column. Rows of 28 px: line symbol,
// destination (all starting at the same place; a train split on the way
// shows all, "Przemysl Glowny/Warszawa Wschodnia"), on step L the platform,
// and the time ("15:15 +9" or "15:24"); a cancelled train has its planned
// time struck through. On step L a warning sign marks the trains that are
// cancelled or have a message.

#include <string>
#include <vector>

#include "ui/canvas.h"
#include "ui/i18n.h"
#include "ui/layout.h"
#include "widgets/db/widget.h"

namespace widgets::db {

struct ColumnOptions {
  std::string station;  // title
  // Age badge of the title ("Stand 14:32"), "" for none.
  std::string note;
  bool note_alert = false;
  TimeFormat time_format = TimeFormat::kDelay;
  ui::Language language = ui::Language::kGerman;
  ui::SizeStep step = ui::SizeStep::kM;
  int incident_lines = 0;
  // Two sections, long-distance and regional (only if both are chosen).
  bool split = false;
};

// Width of the line symbol for a label (at least 36 px).
int symbolWidth(const std::string& label);

// The label in the symbol: the line, or only the category if the line is
// wider than "FLX 1234" (on step L wider than "NJ 40420" and "TGV 9577") or
// a long-distance train is drawn on step S.
std::string symbolLabel(const Departure& departure, ui::SizeStep step);

// Draws title, messages and departures (those still to come at now_s).
// Returns the number of departures drawn; the lines of the disruption text
// are copied to incident_lines if given (tests).
int drawBoardColumn(ui::Canvas& canvas, const Board& board, const ColumnOptions& options,
                    int64_t now_s, std::vector<std::string>* incident_lines = nullptr);

class BoardColumnView : public View {
 public:
  // source must outlive the view.
  BoardColumnView(const DbSource& source, ui::SizeStep step) : source_(source), step_(step) {}
  std::vector<const DataSource*> sources() const override { return {&source_}; }
  std::string title(ui::Language language) const override;
  void draw(ui::Canvas& canvas, const DrawContext& context) override;
  void drawTitle(ui::Canvas& canvas, ui::Language language) override;

 private:
  const DbSource& source_;
  ui::SizeStep step_;
};

}  // namespace widgets::db
