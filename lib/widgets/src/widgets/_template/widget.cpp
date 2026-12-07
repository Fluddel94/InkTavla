#include "widgets/_template/widget.h"

#include "ui/elements.h"
#include "ui/fonts.h"
#include "ui/text.h"
#include "widgets/_template/texts.h"

namespace widgets::_template {

namespace {

constexpr char kPath[] = "widgets._template";

// Baselines of the text below the title.
constexpr int kFirstLine = 70;
constexpr int kLineHeight = 26;
constexpr int kMaxLines = 7;

class NoteColumnView : public View {
 public:
  explicit NoteColumnView(const NoteSource& source) : source_(source) {}

  std::vector<const DataSource*> sources() const override { return {&source_}; }
  std::string title(ui::Language language) const override { return label(language, Label::kTitle); }

  // The canvas is as wide as the column: place everything by canvas.width().
  void draw(ui::Canvas& canvas, const DrawContext& context) override {
    ui::drawColumnTitle(canvas, 0, canvas.width(), ui::kColumnTitleBaseline,
                        title(context.language), context.note, nullptr, context.note_alert);
    const bool centered = source_.config().centered;
    int baseline = kFirstLine;
    for (const std::string& line :
         ui::wrapText(ui::fonts::kRobotoCondensedMedium20, source_.config().message, canvas.width(),
                      kMaxLines, nullptr, true)) {
      ui::drawText(canvas, ui::fonts::kRobotoCondensedMedium20, centered ? canvas.width() / 2 : 0,
                   baseline, line, ui::Color::kBlack,
                   centered ? ui::Align::kCenter : ui::Align::kLeft);
      baseline += kLineHeight;
    }
  }

 private:
  const NoteSource& source_;
};

}  // namespace

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues) {
  Config c;
  if (section.isNull()) return c;
  core::reportUnknownKeys(section, {"message", "centered"}, kPath, issues);
  c.message = core::readString(section, "message", "", 120, kPath, issues);
  c.centered = core::readBool(section, "centered", false, kPath, issues);
  return c;
}

SetupMessage NoteSource::setupMessage(ui::Language language) const {
  return {label(language, Label::kMessageMissing),
          ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, core::ConfigIssues& issues) {
  return std::make_unique<NoteSource>(parseConfig(section, issues));
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  (void)step;  // the view stretches; a widget may show more in wider columns
  return std::make_unique<NoteColumnView>(static_cast<const NoteSource&>(source));
}

}  // namespace widgets::_template
