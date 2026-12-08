#include "widgets/wifi_qr/texts.h"

namespace widgets::wifi_qr {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kTitle:
      return de ? "WLAN" : "Wi-Fi";
    case Label::kNetwork:
      return de ? "Netzwerk" : "Network";
    case Label::kPassword:
      return de ? "Passwort" : "Password";
    case Label::kNameMissing:
      return de ? "Netzwerkname fehlt" : "Network name missing";
    case Label::kTooLong:
      return de ? "Passwort zu lang" : "Password too long";
  }
  return "";
}

}  // namespace widgets::wifi_qr
