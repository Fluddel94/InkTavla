#pragma once

// Texts (labels) of the weather widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::weather {

enum class Label {
  kLocationMissing,  // weather widget without coordinates
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::weather
