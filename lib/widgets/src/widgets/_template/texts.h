#pragma once

// Texts (labels) of the widget on the display, German and English.

#include "ui/i18n.h"

namespace widgets::_template {

enum class Label {
  kTitle,
  kMessageMissing,  // no text configured
};

const char* label(ui::Language language, Label id);

}  // namespace widgets::_template
