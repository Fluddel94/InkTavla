#include "widgets/route/widget.h"

#include <utility>

#include "core/psram.h"

namespace widgets::route {

FetchError errorForStatus(int status) {
  if (status == 401 || status == 403) return FetchError::kKey;
  if (status == 429) return FetchError::kQuota;
  if (status == 400 || status == 404) return FetchError::kPlaces;
  return FetchError::kNetwork;
}

RouteSource::RouteSource(Config config, Source& api) : config_(std::move(config)), api_(api) {}

core::Schedule RouteSource::schedule() const {
  core::Schedule s;
  s.interval_s = intervalSeconds(config_.window);
  // Seconds 46-59: the answer takes up to ~10 s and so never meets the
  // departures, which fetch in seconds 20-45.
  s.offset_s = 46;
  s.retry_s = 60;
  s.spread_s = 13;
  s.window = config_.window;
  return s;
}

SetupMessage RouteSource::setupMessage(ui::Language language) const {
  const ui::Text what =
      api_.configured() ? ui::Text::kRoutePlacesMissing : ui::Text::kRouteKeyMissing;
  return {ui::text(language, what), ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

Problem RouteSource::problem(ui::Language language) const {
  switch (error_) {
    case FetchError::kKey:
      return {ui::text(language, ui::Text::kRouteCheckKey),
              ui::text(language, ui::Text::kCheckOnSettingsPage), true};
    case FetchError::kQuota:
      return {ui::text(language, ui::Text::kRouteQuota), "", false};
    case FetchError::kPlaces:
      return {ui::text(language, ui::Text::kRouteNoRoute),
              ui::text(language, ui::Text::kCheckOnSettingsPage), true};
    case FetchError::kNetwork:
    case FetchError::kNone:
      break;
  }
  return {};
}

bool RouteSource::fetch(int64_t wall_s) {
  JsonDocument doc(core::jsonAllocator());
  if (!api_.fetchRoutes(config_, doc)) {
    error_ = api_.lastError();
    return false;
  }
  Trip trip;
  if (!buildTrip(doc.as<JsonObjectConst>(), config_.alternatives, trip_, wall_s, trip)) {
    error_ = FetchError::kPlaces;
    return false;
  }
  trip_ = std::move(trip);
  error_ = FetchError::kNone;
  return true;
}

}  // namespace widgets::route
