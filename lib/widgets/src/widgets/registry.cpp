#include "widgets/registry.h"

#include <string>

namespace widgets {

const core::SecretList& widgetSecrets() {
  static const core::SecretList secrets = [] {
    core::SecretList list;
    for (const WidgetType& type : widgetTypes()) {
      if (type.secret != nullptr) list.push_back(*type.secret);
    }
    return list;
  }();
  return secrets;
}

const WidgetType* findWidgetType(std::string_view id) {
  for (const WidgetType& type : widgetTypes()) {
    if (id == type.id) return &type;
  }
  return nullptr;
}

bool bandEnabled(JsonObjectConst root, const WidgetType& type, core::ConfigIssues& issues) {
  const JsonObjectConst section = root["widgets"][type.id].as<JsonObjectConst>();
  if (section.isNull() || section["band"].isNull()) return type.band_default;
  const std::string path = std::string("widgets.") + type.id;
  if (!type.band) {
    issues.push_back(
        {core::configPath(path, "band"), "this widget has nothing for the band; ignored"});
    return true;
  }
  return core::readBool(section, "band", type.band_default, path, issues);
}

ui::LayoutOptions layoutOptions(const std::vector<std::string>& slots, bool dividers, int wide) {
  ui::LayoutOptions options;
  options.dividers = dividers;
  if (slots.size() == 2) {
    options.columns = 2;
    return options;
  }
  options.columns = 3;
  if (wide >= 0 && wide < 3) {
    options.wide_column = wide;
    return options;
  }
  for (size_t i = 0; i < slots.size() && i < 3; i++) {
    const WidgetType* type = findWidgetType(slots[i]);
    if (type != nullptr && type->min_step >= ui::SizeStep::kM) {
      options.wide_column = static_cast<int>(i);
      break;
    }
  }
  return options;
}

std::string settingsLayoutJson() {
  JsonDocument doc;
  JsonArray widgets = doc["widgets"].to<JsonArray>();
  for (const WidgetType& type : widgetTypes()) {
    JsonObject w = widgets.add<JsonObject>();
    w["id"] = type.id;
    w["min"] = ui::sizeStepName(type.min_step);
    w["band"] = type.band;
    if (type.band_alone) w["band_alone"] = true;
    if (!type.band_default) w["band_default"] = false;
  }
  JsonArray layouts = doc["layouts"].to<JsonArray>();
  for (int columns = ui::kMaxColumns; columns >= ui::kMinColumns; columns--) {
    ui::LayoutOptions options;
    options.columns = columns;
    JsonObject l = layouts.add<JsonObject>();
    JsonArray steps = l["steps"].to<JsonArray>();
    for (ui::SizeStep step : ui::screenLayout(options).steps) steps.add(ui::sizeStepName(step));
    if (columns == 3) l["wide"] = ui::sizeStepName(ui::SizeStep::kM);
  }
  JsonObject steps = doc["steps"].to<JsonObject>();
  for (ui::SizeStep step : {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}) {
    steps[ui::sizeStepName(step)] = ui::stepWidth(step);
  }
  JsonObject screen = doc["screen"].to<JsonObject>();
  screen["width"] = ui::kScreenWidth;
  screen["height"] = ui::kScreenHeight;
  screen["band"] = ui::kBriefingBandHeight;
  screen["margin"] = ui::kMargin;
  screen["gap"] = ui::kColumnGap;
  std::string text;
  serializeJson(doc, text);
  // Members only, without the braces (empty if out of memory).
  if (text.size() < 2) return "";
  return text.substr(1, text.size() - 2);
}

}  // namespace widgets
