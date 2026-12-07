#include "widgets/_template/texts.h"

namespace widgets::_template {

const char* label(ui::Language language, Label id) {
  const bool de = language == ui::Language::kGerman;
  switch (id) {
    case Label::kTitle:
      return de ? "Notiz" : "Note";
    case Label::kMessageMissing:
      return de ? "Text fehlt" : "Text missing";
  }
  return "";
}

}  // namespace widgets::_template
