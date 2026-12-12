#pragma once

// Template of a widget: a column with a text from the configuration. Copy the
// folder to start a new one (docs/widgets/adding-a-widget.md). It is built
// and tested, but not in the list of widgets, so the firmware leaves it out.

#include <ArduinoJson.h>

#include <memory>
#include <string>
#include <utility>

#include "core/config.h"
#include "ui/layout.h"
#include "widgets/widget.h"

namespace widgets::_template {

// The section "widgets._template" of the configuration.
struct Config {
  std::string message;
  bool centered = false;
};

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues);

// Data source: here only the configuration. A widget with data of its own
// fetches it in fetch() (see the other widgets) and says when in schedule():
// each widget has its seconds of the minute (offset_s + random spread_s;
// second 1 redraws the minute): calendar and weather 2-15, departures
// 20-45, route 46-59. Rare or large fetches take 2-15, fetches every minute
// a free range, never without spread_s (fair use). After a failure the core
// doubles the wait from retry_s up to the interval and pauses 30 min after
// HTTP 429 (core/http.h); overlaps only wait (one fetch after the other).
// While it fetches, checkpoints draw the view (core/fetch_checkpoint.h): change
// the visible data only at the end of fetch(), and call
// core::fetchCheckpoint() in long calculations.
class NoteSource : public DataSource {
 public:
  explicit NoteSource(Config config) : config_(std::move(config)) {}

  const char* id() const override { return "_template"; }
  SetupMessage setupMessage(ui::Language language) const override;
  bool isSetUp() const override { return !config_.message.empty(); }

  const Config& config() const { return config_; }

 private:
  Config config_;
};

std::unique_ptr<DataSource> createSource(JsonObjectConst section, core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::_template
