#pragma once

// Wi-Fi QR code: a phone camera joins the network, e.g. the guest network.
// The name comes from the configuration, the password is a secret (NVS
// "wifi_qr_pass"); the device's own network is not used. Nothing is fetched.

#include <ArduinoJson.h>

#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/config.h"
#include "ui/font.h"
#include "ui/layout.h"
#include "widgets/widget.h"

namespace widgets::wifi_qr {

// The section "widgets.wifi_qr" of the configuration.
struct Config {
  std::string ssid;
  bool show_ssid = true;
  bool show_password = true;
};

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues);

// Content of the QR code, "WIFI:T:WPA;S:name;P:password;;"; without a
// password the network is open ("T:nopass").
std::string qrPayload(std::string_view ssid, std::string_view password);

// Lines of a password: never shortened, broken after a "-" or at a space if
// the line has one, else between any two characters.
std::vector<std::string> wrapPassword(const ui::Font& font, std::string_view password,
                                      int max_width);

class WifiSource : public DataSource {
 public:
  WifiSource(Config config, std::string password)
      : config_(std::move(config)), password_(std::move(password)) {}

  const char* id() const override { return "wifi_qr"; }
  SetupMessage setupMessage(ui::Language language) const override;
  bool isSetUp() const override { return !config_.ssid.empty(); }

  const Config& config() const { return config_; }
  const std::string& password() const { return password_; }

 private:
  Config config_;
  std::string password_;  // never logged
};

std::unique_ptr<DataSource> createSource(JsonObjectConst section, core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::wifi_qr
