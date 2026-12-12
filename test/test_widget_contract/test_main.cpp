// What every widget has to keep, checked for each one in the list (and for
// the template): its source copes with no configuration and with empty,
// broken, cut and very large answers (a broken or cut one fails and keeps
// the old data), changes its visible data only at the end of fetch() (a
// checkpoint in the middle draws the old data, core/fetch_checkpoint.h), and
// its view draws only inside its column at every size step it is made for. Nothing here knows a
// widget by name (except the template, which is not in the list); what differs is in the widget's
// testing.h.

#include <unity.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "core/fetch_checkpoint.h"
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

// Remembers what is drawn as a running hash (FNV-1a).
class HashCanvas : public ui::Canvas {
 public:
  HashCanvas(int width, int height) : width_(width), height_(height) {}
  uint16_t width() const override { return width_; }
  uint16_t height() const override { return height_; }
  void setPixel(int x, int y, ui::Color color) override { add({0, x, y, 1, 1, int(color)}); }
  void fillRect(int x, int y, int w, int h, ui::Color color) override {
    add({1, x, y, w, h, int(color)});
  }
  void add(std::initializer_list<int> values) {
    for (int v : values) hash = (hash ^ static_cast<uint32_t>(v)) * 1099511628211ull;
  }
  uint64_t hash = 14695981039346656037ull;

 private:
  int width_;
  int height_;
};

// What a source shows: its views at every step and its part of the band.
uint64_t picture(const widgets::WidgetType& type, const widgets::DataSource& source) {
  const int height = ui::contentOf(ui::screenLayout(), 0).h;
  HashCanvas canvas(800, height);
  for (ui::SizeStep step : {ui::SizeStep::kS, ui::SizeStep::kM, ui::SizeStep::kL}) {
    if (!type.fits(step) || !source.isSetUp()) continue;
    std::unique_ptr<widgets::View> view = type.create_view(source, step);
    widgets::DrawContext context;
    context.now_s = kNow;
    context.network_connected = true;
    context.sources.resize(view->sources().size());
    for (widgets::SourceStatus& status : context.sources) status.last_success_wall_s = kNow;
    view->draw(canvas, context);
  }
  widgets::BandContext band;
  band.now_s = kNow;
  const widgets::Part part = source.bandPart(band);
  for (const std::string* text : {&part.text, &part.shorter, &part.longer, &part.shortest}) {
    for (char c : *text) canvas.add({c});
  }
  return canvas.hash;
}

// Fetches; the checkpoints in it (the replay's, the widget's own) must draw
// exactly what was shown before (only the first few are drawn: a large
// calendar runs one per series).
bool fetchWithCheckpoints(const widgets::WidgetType& type, widgets::DataSource& source,
                          const std::string& what) {
  const uint64_t before = picture(type, source);
  int calls = 0;
  core::setFetchCheckpoint([&]() -> uint32_t {
    if (calls++ < 3) {
      TEST_ASSERT_TRUE_MESSAGE(picture(type, source) == before,
                               (what + ": visible data changed before the end of fetch()").c_str());
    }
    return 0;
  });
  const bool ok = source.fetch(kNow);
  core::setFetchCheckpoint(nullptr);
  TEST_ASSERT_TRUE_MESSAGE(calls > 0, (what + ": no checkpoint").c_str());
  return ok;
}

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
    // Empty, broken, HTML and cut answers (positions above) must fail.
    const std::vector<size_t> failing = {0, 1, 5, 6};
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
        const bool ok = fetchWithCheckpoints(subject.type, *source, what);
        // The large one is read, so the checks reach the widget's parser and
        // drawing.
        if (std::find(failing.begin(), failing.end(), i) != failing.end()) {
          TEST_ASSERT_FALSE_MESSAGE(ok, what.c_str());
        }
        if (i == answers.size() - 1) TEST_ASSERT_TRUE_MESSAGE(ok, what.c_str());
        set_up |= checkDrawing(subject.type, *source, what);
      }
      // After the good large answer a broken one fails and the old data stays.
      const uint64_t good = picture(subject.type, *source);
      for (size_t i : failing) {
        body = answers[i];
        const std::string what = id + " " + config + " old data, answer " + std::to_string(i);
        TEST_ASSERT_FALSE_MESSAGE(fetchWithCheckpoints(subject.type, *source, what), what.c_str());
        TEST_ASSERT_TRUE_MESSAGE(picture(subject.type, *source) == good, what.c_str());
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
// A failed test must not leave a checkpoint pointing to its stack (T1).
void tearDown() { core::setFetchCheckpoint(nullptr); }

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_every_widget_keeps_the_contract);
  return UNITY_END();
}
