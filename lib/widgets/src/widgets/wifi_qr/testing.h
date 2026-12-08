#pragma once

// What the tests need to know about this widget (included by the tests only,
// not part of the firmware).

#include <memory>
#include <string>

#include "widgets/wifi_qr/widget.h"

namespace widgets::wifi_qr::testing {

inline bool readSetting(JsonObjectConst section, const std::string& key, JsonVariant out,
                        core::ConfigIssues& issues) {
  const Config c = parseConfig(section, issues);
  if (key == "ssid") return out.set(c.ssid);
  if (key == "show_ssid") return out.set(c.show_ssid);
  if (key == "show_password") return out.set(c.show_password);
  return key.empty();
}

inline std::unique_ptr<DataSource> setUpSource() {
  Config c;
  c.ssid = "Example-Guest";
  return std::make_unique<WifiSource>(c, "invented-password-42");
}

}  // namespace widgets::wifi_qr::testing
