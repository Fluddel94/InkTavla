#include "widgets/calendar/setup.h"

#if defined(ARDUINO)
#include <ctime>

#include "core/secrets.h"
#include "core/syslog.h"
#include "widgets/calendar/address_test.h"

namespace widgets::calendar {

void addSettingsRoutes(std::vector<core::SettingsRoute>& routes) {
  // "Adresse testen": the address typed in (not saved), else the saved one.
  // Never sent back and never logged (it is a secret).
  routes.push_back(
      {"calendar/test",
       [](const auto& args, std::string& json) {
         std::string url = core::settingsArgument(args, "url");
         if (url.empty()) {
           core::NvsSecretStore secrets;
           secrets.read(kSecret.name, url);
         }
         std::string reason;
         if (url.empty() || !core::checkSecret(kSecret.name, url, reason)) {
           json = url.empty() ? R"({"ok":false,"error":"no_address"})"
                              : R"({"ok":false,"error":"invalid"})";
           return true;
         }
         UrlSource source(url);
         const AddressTest test = testAddress(source, static_cast<int64_t>(time(nullptr)));
         if (test.outcome == TestOutcome::kOk) {
           core::logInfo("calendar", "address test: works, %u events in %d days",
                         static_cast<unsigned>(test.events), kTestDays);
         } else {
           core::logWarning("calendar", "address test failed: %s", testOutcomeName(test.outcome));
         }
         json = addressTestJson(test);
         return true;
       },
       true});
}

}  // namespace widgets::calendar
#endif
