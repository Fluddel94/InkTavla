#include "widgets/placeholder.h"

#include "widgets/registry.h"

namespace widgets {

PlaceholderView PlaceholderView::notAvailable(std::string id) {
  return PlaceholderView(std::move(id), ui::Text::kNotSetUp, "");
}

PlaceholderView PlaceholderView::doesNotFit(std::string id) {
  return PlaceholderView(std::move(id), ui::Text::kDoesNotFit, "config.json: layout.slots");
}

std::string PlaceholderView::title(ui::Language language) const {
  const WidgetType* type = findWidgetType(id_);
  return type == nullptr ? id_ : type->name(language);
}

void PlaceholderView::draw(ui::Canvas& canvas, const DrawContext& context) {
  const std::string detail =
      detail_.empty() ? ui::text(context.language, ui::Text::kNotAvailable) : detail_;
  drawMessage(canvas, context.language, ui::text(context.language, message_), detail);
}

}  // namespace widgets
