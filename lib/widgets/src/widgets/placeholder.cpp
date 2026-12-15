#include "widgets/placeholder.h"

#include "widgets/registry.h"

namespace widgets {

PlaceholderView PlaceholderView::notAvailable(std::string id) {
  return PlaceholderView(std::move(id), ui::Text::kNotSetUp, ui::Text::kNotAvailable);
}

PlaceholderView PlaceholderView::doesNotFit(std::string id) {
  return PlaceholderView(std::move(id), ui::Text::kDoesNotFit, ui::Text::kCheckOnSettingsPage);
}

std::string PlaceholderView::title(ui::Language language) const {
  const WidgetType* type = findWidgetType(id_);
  return type == nullptr ? id_ : type->name(language);
}

void PlaceholderView::draw(ui::Canvas& canvas, const DrawContext& context) {
  drawMessage(canvas, context.language, ui::text(context.language, message_),
              ui::text(context.language, detail_));
}

}  // namespace widgets
