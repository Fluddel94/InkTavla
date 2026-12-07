#include "widgets/weather/api.h"

#include <cstdio>

#if defined(ARDUINO)
#include "core/http.h"
#endif

namespace widgets::weather {

std::string forecastUrl(const Config& config) {
  char coordinates[64];
  std::snprintf(coordinates, sizeof(coordinates), "latitude=%.4f&longitude=%.4f", config.latitude,
                config.longitude);
  std::string url = "https://api.open-meteo.com/v1/forecast?";
  url += coordinates;
  url +=
      "&current=temperature_2m,weather_code,is_day"
      "&hourly=temperature_2m,precipitation_probability,precipitation,sunshine_duration,"
      "wind_gusts_10m,weather_code,is_day"
      "&daily=weather_code,temperature_2m_max,temperature_2m_min"
      "&timezone=auto&timeformat=unixtime&forecast_days=6";
  return url;
}

#if defined(ARDUINO)
bool ApiSource::fetchForecast(const Config& config, JsonDocument& doc) {
  return core::fetchJsonStream(forecastUrl(config), doc, forecastFilter());
}

Source* deviceSource() {
  static ApiSource api;
  return &api;
}
#endif

}  // namespace widgets::weather
