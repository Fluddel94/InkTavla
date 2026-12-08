#pragma once

// Texts (labels) of the widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::wifi_qr {

enum class Label {
  kTitle,
  kNetwork,
  kPassword,
  kNameMissing,  // no network name configured
  kTooLong,      // does not fit into a QR code
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::wifi_qr
