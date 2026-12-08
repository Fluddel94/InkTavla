#include "widgets/wifi_qr/widget.h"

#include <algorithm>

#include "ui/elements.h"
#include "ui/fonts.h"
#include "ui/icons.h"
#include "ui/qr.h"
#include "ui/text.h"
#include "widgets/generated_widgets.h"
#include "widgets/wifi_qr/texts.h"

#if defined(ARDUINO)
#include "core/secrets.h"
#endif

namespace widgets::wifi_qr {

namespace {

constexpr char kPath[] = "widgets.wifi_qr";

// Title symbol, 16 x 16.
constexpr uint8_t kWifiBits[] = {
    0x00, 0x00, 0x00, 0x00, 0x07, 0xE0, 0x3F, 0xFC, 0x78, 0x1E, 0x60, 0x06, 0x03, 0xC0, 0x0F, 0xF0,
    0x1C, 0x38, 0x00, 0x00, 0x00, 0x00, 0x03, 0xC0, 0x03, 0xC0, 0x03, 0xC0, 0x00, 0x00, 0x00, 0x00,
};
constexpr ui::Icon kWifiIcon = {16, 16, kWifiBits};

constexpr int kQrTop = 40;
// The module (one square of the code) is 5 px where there is room; below
// 3 px a phone may not read it from a distance, so text is left out instead.
constexpr int kMaxModule = 5;
constexpr int kMinModule = 3;
constexpr int kQuiet = 2;
constexpr int kLineHeight = 24;
// Wide column: largest code (so that the text beside it has room), gap right
// of it, least width of the text and height of the label above a value.
constexpr int kWideCodeMax = 192;
constexpr int kGap = 16;
constexpr int kTextMinWidth = 150;
constexpr int kLabelHeight = 22;
constexpr int kBlockGap = 14;

const ui::Font& kNameFont = ui::fonts::kRobotoCondensedBold20;
// Serifs tell I, l and 1 apart.
const ui::Font& kPasswordFont = ui::fonts::kFraunces20;

int moduleFor(const ui::QrCode& code, int max_px) {
  return std::min(kMaxModule, ui::qrModuleFor(code, max_px, kQuiet));
}

class WifiColumnView : public View {
 public:
  WifiColumnView(const WifiSource& source, bool wide)
      : source_(source), wide_(wide), code_(qrPayload(source.config().ssid, source.password())) {}

  std::vector<const DataSource*> sources() const override { return {&source_}; }
  std::string title(ui::Language language) const override { return label(language, Label::kTitle); }

  void draw(ui::Canvas& canvas, const DrawContext& context) override {
    if (code_.size() == 0) {
      drawMessage(canvas, context.language, label(context.language, Label::kTooLong), "");
      return;
    }
    ui::drawColumnTitle(canvas, 0, canvas.width(), ui::kColumnTitleBaseline,
                        title(context.language), context.note, &kWifiIcon, context.note_alert);
    const Config& config = source_.config();
    const bool name = config.show_ssid;
    const bool password = config.show_password && !source_.password().empty();
    if (wide_) {
      drawWide(canvas, context.language, name, password);
    } else {
      drawNarrow(canvas, name, password);
    }
  }

 private:
  // Code in the middle, name and password below it.
  void drawNarrow(ui::Canvas& canvas, bool name, bool password) const {
    const int width = canvas.width();
    std::vector<std::string> lines;
    if (password) lines = wrapPassword(kPasswordFont, source_.password(), width);
    // Long passwords: first the code gets smaller, then the name goes, then
    // the password (never shown cut off).
    int module = 0;
    bool show_name = false;
    bool show_password = false;
    for (int attempt = 0; attempt < 4 && module < kMinModule; attempt++) {
      show_name = name && (attempt == 0 || attempt == 2);
      show_password = password && attempt < 2;
      const int count = (show_name ? 1 : 0) + (show_password ? static_cast<int>(lines.size()) : 0);
      module = moduleFor(code_, std::min(width, canvas.height() - kQrTop - count * kLineHeight));
    }
    const int side = ui::qrPixelSize(code_, module, kQuiet);
    ui::drawQrCode(canvas, (width - side) / 2, kQrTop, code_, module, kQuiet);
    int baseline = kQrTop + side + 18;
    if (show_name) {
      ui::drawText(canvas, kNameFont, width / 2, baseline,
                   ui::fitTextEllipsis(kNameFont, source_.config().ssid, width), ui::Color::kBlack,
                   ui::Align::kCenter);
      baseline += kLineHeight;
    }
    if (!show_password) return;
    for (const std::string& line : lines) {
      ui::drawText(canvas, kPasswordFont, width / 2, baseline, line, ui::Color::kBlack,
                   ui::Align::kCenter);
      baseline += kLineHeight;
    }
  }

  // Code on the left, labelled values beside it.
  void drawWide(ui::Canvas& canvas, ui::Language language, bool name, bool password) const {
    const int width = canvas.width();
    const int bottom = canvas.height();
    const bool text = name || password;
    const int module = moduleFor(
        code_, text ? std::min(kWideCodeMax, width - kGap - kTextMinWidth) : kWideCodeMax);
    const int side = ui::qrPixelSize(code_, module, kQuiet);
    ui::drawQrCode(canvas, text ? 0 : (width - side) / 2, kQrTop, code_, module, kQuiet);

    const int x = side + kGap;
    const int top = kQrTop + 10;  // level with the code inside its quiet zone
    std::vector<std::string> lines;
    if (password) lines = wrapPassword(kPasswordFont, source_.password(), width - x);
    const int password_height = kLabelHeight + static_cast<int>(lines.size()) * kLineHeight;
    int y = top;
    if (name) {
      // A long password: the name gets one line instead of two.
      const int room = bottom - top - kLabelHeight - kBlockGap - (password ? password_height : 0);
      const int name_lines = room >= 2 * kLineHeight ? 2 : 1;
      y = drawBlock(canvas, x, y, label(language, Label::kNetwork), kNameFont,
                    ui::wrapText(kNameFont, source_.config().ssid, width - x, name_lines, nullptr,
                                 false, true));
    }
    // The password is never shown cut off.
    if (password && y + password_height <= bottom) {
      drawBlock(canvas, x, y, label(language, Label::kPassword), kPasswordFont, lines);
    }
  }

  // Small spaced capitals with the value below; returns the top of the next.
  static int drawBlock(ui::Canvas& canvas, int x, int y, const char* heading, const ui::Font& font,
                       const std::vector<std::string>& lines) {
    ui::drawTrackedText(canvas, ui::fonts::kRobotoCondensedBold15, x, y + 12, ui::toUpper(heading),
                        16);
    int baseline = y + kLabelHeight + 17;
    for (const std::string& line : lines) {
      ui::drawText(canvas, font, x, baseline, line);
      baseline += kLineHeight;
    }
    return y + kLabelHeight + static_cast<int>(lines.size()) * kLineHeight + kBlockGap;
  }

  const WifiSource& source_;
  const bool wide_;
  const ui::QrCode code_;
};

void appendEscaped(std::string& out, std::string_view value) {
  for (char c : value) {
    if (c == '\\' || c == ';' || c == ',' || c == ':' || c == '"') out += '\\';
    out += c;
  }
}

}  // namespace

Config parseConfig(JsonObjectConst section, core::ConfigIssues& issues) {
  Config c;
  if (section.isNull()) return c;
  core::reportUnknownKeys(section, {"ssid", "show_ssid", "show_password"}, kPath, issues);
  c.ssid = core::readString(section, "ssid", "", 32, kPath, issues);
  c.show_ssid = core::readBool(section, "show_ssid", true, kPath, issues);
  c.show_password = core::readBool(section, "show_password", true, kPath, issues);
  return c;
}

std::string qrPayload(std::string_view ssid, std::string_view password) {
  std::string out = password.empty() ? "WIFI:T:nopass;S:" : "WIFI:T:WPA;S:";
  appendEscaped(out, ssid);
  if (!password.empty()) {
    out += ";P:";
    appendEscaped(out, password);
  }
  out += ";;";
  return out;
}

std::vector<std::string> wrapPassword(const ui::Font& font, std::string_view password,
                                      int max_width) {
  std::vector<std::string> lines;
  while (!password.empty()) {
    size_t end = password.size();
    while (end > 1 && ui::textWidth(font, password.substr(0, end)) > max_width) end--;
    size_t next = end;
    if (end < password.size()) {
      const size_t mark = password.substr(0, end).find_last_of("- ");
      if (mark != std::string_view::npos && mark > 0) {
        end = password[mark] == '-' ? mark + 1 : mark;
        next = mark + 1;
      }
    }
    lines.emplace_back(password.substr(0, end));
    password.remove_prefix(next);
  }
  return lines;
}

SetupMessage WifiSource::setupMessage(ui::Language language) const {
  return {label(language, Label::kNameMissing), ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, core::ConfigIssues& issues) {
  std::string password;
#if defined(ARDUINO)
  // Saving restarts the device, so reading it here is enough.
  core::NvsSecretStore().read(kSecret.name, password);
#endif
  return std::make_unique<WifiSource>(parseConfig(section, issues), std::move(password));
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<WifiColumnView>(static_cast<const WifiSource&>(source),
                                          step == ui::SizeStep::kL);
}

}  // namespace widgets::wifi_qr
