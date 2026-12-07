#include "widgets/weather/widget.h"

#include <utility>

#include "core/psram.h"
#include "widgets/briefing/sentence.h"
#include "widgets/weather/column_view.h"
#include "widgets/weather/texts.h"

namespace widgets::weather {

WeatherSource::WeatherSource(Config config, Source& api) : config_(std::move(config)), api_(api) {}

SetupMessage WeatherSource::setupMessage(ui::Language language) const {
  return {label(language, Label::kLocationMissing),
          ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

bool WeatherSource::fetch(int64_t wall_s) {
  (void)wall_s;
  JsonDocument doc(core::jsonAllocator());
  if (!api_.fetchForecast(config_, doc)) return false;
  Forecast forecast;
  if (!parseForecast(doc, forecast)) return false;
  forecast_ = std::move(forecast);
  return true;
}

Part WeatherSource::bandPart(const BandContext& context) const {
  return briefing::weatherPart(forecast_, context);
}

BandName WeatherSource::bandName(ui::Language language) const {
  if (language == ui::Language::kGerman) {
    return {"Das Wetter lässt sich gerade nicht abrufen",
            "Das Wetter lässt sich nicht abrufen – bitte die Einstellungen prüfen", "Wetter"};
  }
  return {"The weather cannot be loaded right now",
          "The weather cannot be loaded – please check the settings", "weather"};
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues) {
  Config config = parseConfig(section, issues);
  if (api == nullptr) return nullptr;
  return std::make_unique<WeatherSource>(std::move(config), *api);
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<ForecastColumnView>(static_cast<const WeatherSource&>(source), step);
}

}  // namespace widgets::weather
