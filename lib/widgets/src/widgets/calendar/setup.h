#pragma once

// Help for setting up the calendar on the settings page: "Adresse testen".

#if defined(ARDUINO)
#include <vector>

#include "core/settings_server.h"
#endif

namespace widgets::calendar {

#if defined(ARDUINO)
// The requests of the settings page for this widget (help when setting it
// up); collected by widgets::settingsRoutes().
void addSettingsRoutes(std::vector<core::SettingsRoute>& routes);
#endif

}  // namespace widgets::calendar
