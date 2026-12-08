#pragma once

// Secrets of widgets (e.g. a private iCal address or an API key): entered
// over USB (INKTAVLA SECRET SET, see core/config_command.h) or on the settings
// page, kept only in the device's protected storage (NVS, like the Wi-Fi
// credentials), never part of /config.json, never sent back and never printed.
// Each widget describes its own (SecretSpec); the core gets them as a list
// (widgets::widgetSecrets()).

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace core {

struct SecretSpec {
  const char* widget;  // section "widgets.<widget>" of the configuration
  // NVS key (at most 15 characters), also the name in the USB commands and in
  // the state of the settings page.
  const char* name;
  const char* label;  // for error messages, e.g. "TomTom key"
  // Keys of the section that would hold the secret; stripSecrets() removes
  // them. Unused entries are nullptr.
  const char* config_keys[4];
  // The value may contain spaces (a Wi-Fi password).
  bool spaces = false;
};

using SecretList = std::vector<SecretSpec>;

inline constexpr size_t kMaxSecretBytes = 1024;

// True if the list has a secret with this name.
bool isKnownSecret(const SecretList& list, std::string_view name);

// True if the secret of this name may contain spaces.
bool allowsSpaces(const SecretList& list, std::string_view name);

// Checks a value before it is saved: printable ASCII, spaces only where
// allowed (SecretSpec::spaces); names ending in "_url" need an https:// (or webcal://) address,
// since services on the internet are only requested over HTTPS. False with a reason.
bool checkSecret(std::string_view name, std::string_view value, std::string& reason,
                 bool spaces = false);

// An address as it is requested: webcal:// becomes https://.
std::string secretUrl(std::string_view value);

class SecretStore {
 public:
  virtual ~SecretStore() = default;
  virtual bool write(const char* name, const std::string& value) = 0;
  virtual bool erase(const char* name) = 0;
  virtual bool read(const char* name, std::string& value) = 0;
  bool has(const char* name) {
    std::string value;
    return read(name, value) && !value.empty();
  }
};

// " <name>=set" or " <name>=unset" for each secret ("INKTAVLA INFO"); never a
// value.
std::string secretStates(const SecretList& list, SecretStore& store);

#if defined(ARDUINO)
// NVS namespace "secrets", one key per name (never rename them: existing
// devices would lose their settings).
class NvsSecretStore : public SecretStore {
 public:
  bool write(const char* name, const std::string& value) override;
  bool erase(const char* name) override;
  bool read(const char* name, std::string& value) override;
};
#endif

}  // namespace core
