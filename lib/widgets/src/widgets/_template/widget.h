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
// fetches it in fetch() (see the other widgets).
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
