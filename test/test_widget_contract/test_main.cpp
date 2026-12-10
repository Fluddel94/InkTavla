// What every widget has to keep, checked for each one in the list (and for
// the template): its source copes with no configuration and with empty,
// broken, cut and very large answers, and its view draws only inside its
// column at every size step it is made for. Nothing here knows a widget by
// name (except the template, which is not in the list); what differs is in
// the widget's testing.h.

#include <unity.h>

#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "ui/layout.h"
#include "widgets/_template/testing.h"
#include "widgets/generated_testing.h"

namespace {

constexpr int64_t kNow = 1792431000;  // 2026-10-19 18:30 in Germany

// Counts what would be drawn outside the canvas (the screen cuts it off).
class GuardCanvas : public ui::Canvas {
 public:
  GuardCanvas(int width, int height) : width_(width), height_(height) {}
  uint16_t width() const override { return width_; }
  uint16_t height() const override { return height_; }
  void setPixel(int x, int y, ui::Color) override {
    if (x < 0 || y < 0 || x >= width_ || y >= height_) note(x, y);
    drawn++;
  }
  void fillRect(int x, int y, int w, int h, ui::Color) override {
    if (w <= 0 || h <= 0) return;
    if (x < 0 || y < 0 || x + w > width_ || y + h > height_) note(x, y);
    drawn++;
  }
  int drawn = 0;
  std::string outside;  // the first place outside, "" if none

 private:
  void note(int x, int y) {
    if (outside.empty()) outside = std::to_string(x) + "," + std::to_string(y);
  }
  int width_;
  int height_;
};

struct Subject {
  widgets::WidgetType type;
  std::string (*large_response)(int64_t);
  std::unique_ptr<widgets::DataSource> (*set_up_source)();
};

std::vector<Subject> subjects() {
  std::vector<Subject> out;
  for (const widgets::WidgetType& type : widgets::widgetTypes()) {
    for (const widgets::testing::Kit& kit : widgets::testing::kits()) {
      if (std::string(kit.id) == type.id) {
        out.push_back({type, kit.large_response, kit.set_up_source});
      }
    }
  }
  const widgets::WidgetType note = {
      "_template",
      ui::SizeStep::kS,
      false,
      false,
      true,
      [](JsonObjectConst root, const widgets::Services&, core::ConfigIssues& issues) {
        return widgets::_template::createSource(core::widgetSection(root, "_template"), issues);
      },
      widgets::_template::createView,
      nullptr,
      nullptr};
  out.push_back({note, nullptr, nullptr});
  return out;
}

// The configurations a widget is tried with: none, and the example of its
// mock.json if it has one.
std::vector<std::string> configs(const std::string& id) {
  std::vector<std::string> out = {"{}"};
  std::ifstream file("lib/widgets/src/widgets/" + id + "/mock.json", std::ios::binary);
  if (!file) return out;
  std::stringstream text;
  text << file.rdbuf();
  JsonDocument mock;
  TEST_ASSERT_FALSE_MESSAGE(deserializeJson(mock, text.str()), id.c_str());
  if (mock["config"].isNull()) return out;
  JsonDocument root;
  root["widgets"][id] = mock["config"];
  out.emplace_back();
  serializeJson(root, out.back());
  return out;
}

// Everything the screen and the band ask of a source and its views. True if
// the source is set up, so its content was drawn.
bool checkDrawing(const widgets::WidgetType& type, const widgets::DataSource& source,
                  const std::string& what) {
  const int height = ui::contentOf(ui::screenLayout(), 0).h;
  for (ui::Language language : {ui::Language::kGerman, ui::Language::kEnglish}) {
    widgets::BandContext band;
    band.now_s = kNow;
    band.language = language;
    source.bandPart(band);
    source.bandName(language);
    const widgets::SetupMessage setup = source.setupMessage(language);
    const widgets::Problem problem = source.problem(language);

    for (ui::SizeStep step : {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}) {
      if (!type.fits(step)) continue;
      const std::string where = what + ", step " + ui::sizeStepName(step);
      std::unique_ptr<widgets::View> view = type.create_view(source, step);
      TEST_ASSERT_NOT_NULL_MESSAGE(view.get(), where.c_str());

      widgets::DrawContext context;
      context.now_s = kNow;
      context.language = language;
      context.network_connected = true;
      context.sources.resize(view->sources().size());
      for (widgets::SourceStatus& status : context.sources) status.last_success_wall_s = kNow;
      GuardCanvas canvas(ui::stepWidth(step), height);
      // Like the screen: without settings only the message.
      if (source.isSetUp()) {
        view->draw(canvas, context);
        context.note = "Stand 14:32";
        context.note_alert = true;
        view->draw(canvas, context);
      }
      view->drawMessage(canvas, language, setup.message, setup.detail);
      view->drawMessage(canvas, language, problem.message, problem.detail);
      view->drawTitle(canvas, language);

      TEST_ASSERT_TRUE_MESSAGE(canvas.drawn > 0, where.c_str());
      TEST_ASSERT_EQUAL_STRING_MESSAGE("", canvas.outside.c_str(),
                                       (where + ": drawn outside at").c_str());
    }
  }
  return source.isSetUp();
}

void test_every_widget_keeps_the_contract() {
  for (const Subject& subject : subjects()) {
    const std::string id = subject.type.id;
    const std::string large = subject.large_response ? subject.large_response(kNow) : "";
    const std::vector<std::string> answers = {
        "",
        "{",
        "[]",
        "{}",
        "null",
        "<!DOCTYPE html><html><body>502 Bad Gateway</body></html>",
        large.substr(0, large.size() / 2),
        large};
    // Each widget has to be drawn with content at least once (mock.json, a
    // replayed answer or set_up_source), not only with its setup message.
    bool set_up = false;

    for (const std::string& config : configs(id)) {
      std::string body;
      widgets::testing::Replays replays;
      JsonDocument root;
      TEST_ASSERT_FALSE(deserializeJson(root, config));
      core::ConfigIssues issues;
      std::unique_ptr<widgets::DataSource> source =
          subject.type.create_source(root.as<JsonObjectConst>(), replays.services(body), issues);
      TEST_ASSERT_NOT_NULL_MESSAGE(source.get(), id.c_str());
      TEST_ASSERT_EQUAL_STRING(id.c_str(), source->id());
      TEST_ASSERT_EQUAL_MESSAGE(subject.large_response != nullptr, source->fetches(), id.c_str());
      set_up |= checkDrawing(subject.type, *source, id + " " + config + " without data");
      if (!source->fetches()) continue;

      for (size_t i = 0; i < answers.size(); i++) {
        body = answers[i];
        const std::string what = id + " " + config + " answer " + std::to_string(i);
        const bool ok = source->fetch(kNow);
        // An empty answer is a failure; the large one is read, so the checks
        // reach the widget's parser and drawing.
        if (i == 0) TEST_ASSERT_FALSE_MESSAGE(ok, what.c_str());
        if (i == answers.size() - 1) TEST_ASSERT_TRUE_MESSAGE(ok, what.c_str());
        set_up |= checkDrawing(subject.type, *source, what);
      }
    }
    if (subject.set_up_source != nullptr) {
      std::unique_ptr<widgets::DataSource> source = subject.set_up_source();
      TEST_ASSERT_NOT_NULL_MESSAGE(source.get(), id.c_str());
      TEST_ASSERT_TRUE_MESSAGE(checkDrawing(subject.type, *source, id + " with secret"),
                               id.c_str());
      set_up = true;
    }
    TEST_ASSERT_TRUE_MESSAGE(set_up, (id + " is never set up").c_str());
  }
}

}  // namespace

void setUp() {
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();
}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_widget_keeps_the_contract);
  return UNITY_END();
}
