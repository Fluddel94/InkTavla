#include "core/secrets.h"

#if defined(ARDUINO)
#include <Preferences.h>
#endif

namespace core {

namespace {

bool startsWithNoCase(std::string_view text, std::string_view prefix) {
  if (text.size() < prefix.size()) return false;
  for (size_t i = 0; i < prefix.size(); i++) {
    char c = text[i];
    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    if (c != prefix[i]) return false;
  }
  return true;
}

bool endsWith(std::string_view text, std::string_view suffix) {
  return text.size() >= suffix.size() && text.substr(text.size() - suffix.size()) == suffix;
}

#if defined(ARDUINO)
constexpr char kNamespace[] = "secrets";
#endif

}  // namespace

bool isKnownSecret(const SecretList& list, std::string_view name) {
  for (const SecretSpec& s : list) {
    if (name == s.name) return true;
  }
  return false;
}

bool allowsSpaces(const SecretList& list, std::string_view name) {
  for (const SecretSpec& s : list) {
    if (name == s.name) return s.spaces;
  }
  return false;
}

std::string secretStates(const SecretList& list, SecretStore& store) {
  std::string text;
  for (const SecretSpec& s : list) {
    text += std::string(" ") + s.name + (store.has(s.name) ? "=set" : "=unset");
  }
  return text;
}

bool checkSecret(std::string_view name, std::string_view value, std::string& reason, bool spaces) {
  if (value.empty() || value.size() > kMaxSecretBytes) {
    reason = "must be 1 to " + std::to_string(kMaxSecretBytes) + " characters";
    return false;
  }
  for (char c : value) {
    if (c < ' ' || c > '~' || (c == ' ' && !spaces)) {
      reason = spaces ? "contains characters other than printable ASCII"
                      : "contains spaces or characters other than printable ASCII";
      return false;
    }
  }
  if (endsWith(name, "_url")) {
    const size_t scheme = startsWithNoCase(value, "https://")    ? 8
                          : startsWithNoCase(value, "webcal://") ? 9
                                                                 : 0;
    if (scheme == 0) {
      reason = "must start with https:// or webcal://";
      return false;
    }
    if (value.size() <= scheme) {
      reason = "address without a host";
      return false;
    }
  }
  return true;
}

std::string secretUrl(std::string_view value) {
  if (startsWithNoCase(value, "webcal://")) return "https://" + std::string(value.substr(9));
  return std::string(value);
}

#if defined(ARDUINO)
bool NvsSecretStore::write(const char* name, const std::string& value) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  const bool ok = prefs.putString(name, value.c_str()) == value.size();
  prefs.end();
  return ok;
}

bool NvsSecretStore::erase(const char* name) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, false)) return false;
  if (prefs.isKey(name)) prefs.remove(name);
  prefs.end();
  return true;
}

bool NvsSecretStore::read(const char* name, std::string& value) {
  Preferences prefs;
  if (!prefs.begin(kNamespace, true)) return false;  // namespace not created yet
  const bool found = prefs.isKey(name);
  if (found) value = prefs.getString(name, "").c_str();
  prefs.end();
  return found;
}
#endif

}  // namespace core
