// Wi-Fi QR code: content of the code, line breaks of the password and the
// column in its states (reference picture; INKTAVLA_UPDATE_PREVIEWS=1 writes
// it, see test_ui_preview).

#include <unity.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "hal/png.h"
#include "ui/bitmap.h"
#include "ui/fonts.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "widgets/wifi_qr/widget.h"

namespace {

using widgets::wifi_qr::Config;

std::string readFile(const std::string& path) {
  std::ifstream file(path, std::ios::binary);
  std::stringstream buffer;
  buffer << file.rdbuf();
  return buffer.str();
}

void check(const ui::Bitmap& bitmap, const char* name) {
  const std::string png =
      hal::png::encode(bitmap.data(), bitmap.width(), bitmap.height(), bitmap.stride());
  std::filesystem::create_directories(".pio/preview");
  std::ofstream(std::string(".pio/preview/") + name + ".png", std::ios::binary) << png;
  const std::string reference = std::string("test/fixtures/ui/") + name + ".png";
  if (std::getenv("INKTAVLA_UPDATE_PREVIEWS") != nullptr) {
    std::ofstream(reference, std::ios::binary) << png;
    return;
  }
  const std::string expected = readFile(reference);
  TEST_ASSERT_TRUE_MESSAGE(!expected.empty(), ("missing reference " + reference).c_str());
  TEST_ASSERT_TRUE_MESSAGE(hal::png::criticalChunks(expected) == png,
                           ("differs from " + reference + ", see .pio/preview/").c_str());
}

void draw(ui::Bitmap& bitmap, int x, int y, ui::SizeStep step, const std::string& ssid,
          const std::string& password, bool texts = true) {
  Config config;
  config.ssid = ssid;
  config.show_ssid = texts;
  config.show_password = texts;
  const widgets::wifi_qr::WifiSource source(config, password);
  ui::BitmapCanvas canvas(bitmap, x, y, ui::stepWidth(step), 260);
  widgets::DrawContext context;
  widgets::wifi_qr::createView(source, step)->draw(canvas, context);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_content_of_the_code() {
  using widgets::wifi_qr::qrPayload;
  TEST_ASSERT_EQUAL_STRING("WIFI:T:WPA;S:Guest;P:two words;;",
                           qrPayload("Guest", "two words").c_str());
  TEST_ASSERT_EQUAL_STRING("WIFI:T:nopass;S:Guest;;", qrPayload("Guest", "").c_str());
  TEST_ASSERT_EQUAL_STRING(R"(WIFI:T:WPA;S:a\;b\,c;P:\\\:\";;)",
                           qrPayload("a;b,c", "\\:\"").c_str());
}

void test_password_lines_are_complete() {
  using widgets::wifi_qr::wrapPassword;
  const ui::Font& font = ui::fonts::kFraunces20;
  auto lines = wrapPassword(font, "blaue-tasse-gruener-loeffel-42", 188);
  TEST_ASSERT_TRUE(lines.size() > 1);
  std::string joined;
  for (const std::string& line : lines) {
    TEST_ASSERT_TRUE(ui::textWidth(font, line) <= 188);
    joined += line;
  }
  TEST_ASSERT_EQUAL_STRING("blaue-tasse-gruener-loeffel-42", joined.c_str());
  TEST_ASSERT_EQUAL_CHAR('-', lines[0].back());
  // Without a mark: between any two characters.
  joined.clear();
  for (const std::string& line : wrapPassword(font, std::string(64, 'W'), 188)) joined += line;
  TEST_ASSERT_EQUAL_size_t(64, joined.size());
  TEST_ASSERT_EQUAL_size_t(0, wrapPassword(font, "", 188).size());
}

void test_columns() {
  const std::string name = "Gaeste-WLAN";
  const std::string password = "blaue-tasse-42";
  // Longest allowed values.
  const std::string long_name = "Ferienwohnung Seeblick Gaestenet";
  const std::string long_password =
      "Il1-O0-Willkommen-bei-uns-am-See-bitte-nicht-weitergeben-2026xyz";
  ui::Bitmap bitmap(800, 520);
  draw(bitmap, 0, 0, ui::SizeStep::kS, name, password);
  draw(bitmap, 240, 0, ui::SizeStep::kS, name, "");
  draw(bitmap, 480, 0, ui::SizeStep::kS, long_name, long_password);
  draw(bitmap, 0, 260, ui::SizeStep::kL, name, password);
  draw(bitmap, 407, 260, ui::SizeStep::kL, long_name, long_password);
  check(bitmap, "wifi_qr_columns");
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_content_of_the_code);
  RUN_TEST(test_password_lines_are_complete);
  RUN_TEST(test_columns);
  return UNITY_END();
}
