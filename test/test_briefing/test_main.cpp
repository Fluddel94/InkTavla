// The "Briefing" layout: the rules of the sentence, the adaptive weather
// chart (also with extreme values) and preview images of the band and the
// columns, compared with the references in test/fixtures/ui/ (update them
// with INKTAVLA_UPDATE_PREVIEWS=1).

#include <unity.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../support/reference_image.h"
#include "core/fault_counts.h"
#include "core/log_texts.h"
#include "core/time.h"
#include "hal/png.h"
#include "ui/bitmap.h"
#include "ui/elements.h"
#include "ui/emoji.h"
#include "ui/fonts.h"
#include "ui/layout.h"
#include "ui/text.h"
#include "widgets/briefing/band.h"
#include "widgets/briefing/sentence.h"
#include "widgets/briefing/start.h"
#include "widgets/briefing/system_page.h"
#include "widgets/calendar/agenda.h"
#include "widgets/calendar/column_view.h"
#include "widgets/calendar/parser.h"
#include "widgets/calendar/texts.h"
#include "widgets/calendar/widget.h"
#include "widgets/mvg/column_view.h"
#include "widgets/mvg/config.h"
#include "widgets/mvg/departures.h"
#include "widgets/mvg/sections.h"
#include "widgets/mvg/widget.h"
#include "widgets/registry.h"
#include "widgets/route/widget.h"
#include "widgets/weather/column_view.h"
#include "widgets/weather/forecast.h"
#include "widgets/weather/widget.h"

namespace {

using test_support::readFile;

namespace br = widgets::briefing;
namespace cal = widgets::calendar;
namespace wx = widgets::weather;
using wx::Condition;

constexpr int64_t kDay = 86400;
// 2026-10-20 00:00 CEST (Tuesday) and 07:42 that morning.
constexpr int64_t kMidnight = 1792447200;
constexpr int64_t kMorning = kMidnight + 7 * 3600 + 42 * 60;
// Departures fixture: 2026-10-19 22:25 CEST.
constexpr int64_t kMvgNow = 1792441500;

// --- Helpers ----------------------------------------------------------------------

void check(const ui::Bitmap& bitmap, const char* name) {
  test_support::checkPng(
      hal::png::encode(bitmap.data(), bitmap.width(), bitmap.height(), bitmap.stride()), name);
}

// A forecast for the day of `midnight`: 24 hourly temperatures and rain
// probabilities, today and the next three days. The precipitation follows the
// probability from 30 % (100 % -> 5 mm, a full bar); the hours have the
// condition `hours` from 30 %, else the one of the day. Daylight from 7 to
// 17 h (the first night hour is 18 h, so tomorrow from 18 h on).
wx::Forecast forecast(const std::vector<float>& temps, const std::vector<int>& rain,
                      Condition hours = Condition::kOvercast,
                      Condition today = Condition::kOvercast, int64_t midnight = kMidnight,
                      bool day = true) {
  wx::Forecast f;
  f.current.time = midnight + 8 * 3600;
  f.current.condition = today;
  f.current.day = day;
  f.current.temperature = temps[8 % temps.size()];
  for (int h = 0; h < 24; h++) {
    wx::Hour hour;
    hour.time = midnight + h * 3600;
    hour.temperature = temps[h % temps.size()];
    hour.rain_probability = rain[h % rain.size()];
    hour.precipitation = hour.rain_probability >= 30 ? hour.rain_probability / 20.0f : 0.0f;
    hour.condition = hour.rain_probability >= 30 ? hours : today;
    hour.day = h >= 7 && h <= 17;
    f.hours.push_back(hour);
  }
  const float low = *std::min_element(temps.begin(), temps.end());
  const float high = *std::max_element(temps.begin(), temps.end());
  const Condition later[] = {Condition::kPartlyCloudy, Condition::kRain, Condition::kOvercast};
  for (int d = 0; d < 4; d++) {
    wx::Day day_values;
    day_values.time = midnight + d * kDay;
    day_values.low = d == 0 ? low : 6.0f + d;
    day_values.high = d == 0 ? high : 12.0f + d;
    day_values.condition = d == 0 ? today : later[d - 1];
    f.days.push_back(day_values);
  }
  return f;
}

std::vector<float> course(float low, float high) {
  // Low in the early morning, high in the afternoon.
  std::vector<float> t;
  for (int h = 0; h < 24; h++) {
    const double x = (h - 15) / 9.0;
    t.push_back(static_cast<float>(high - (high - low) * std::min(1.0, x * x)));
  }
  return t;
}

std::vector<int> rainFrom(int hour, int pct) {
  std::vector<int> r(24, 0);
  for (int h = hour; h < 24; h++) r[h] = pct;
  return r;
}

std::string text(const wx::Forecast& f, int64_t now, ui::Language lang = ui::Language::kGerman) {
  return br::weatherSentence(f, now, lang);
}

// Adds the 24 hours of tomorrow (rain probability and condition per hour).
void addTomorrow(wx::Forecast& f, const std::vector<int>& rain,
                 const std::vector<Condition>& conditions) {
  for (int h = 0; h < 24; h++) {
    wx::Hour hour;
    hour.time = kMidnight + kDay + h * 3600;
    hour.temperature = 10;
    hour.rain_probability = rain[h % rain.size()];
    hour.precipitation = hour.rain_probability >= 30 ? hour.rain_probability / 20.0f : 0.0f;
    hour.condition = conditions[h % conditions.size()];
    f.hours.push_back(hour);
  }
}

// An hour of the day symbol tests.
wx::Hour hour(Condition c, float mm = 0, float sunshine = -1) {
  wx::Hour h;
  h.condition = c;
  h.precipitation = mm;
  h.sunshine = sunshine;
  return h;
}

Condition span(const std::vector<wx::Hour>& hours) {
  std::vector<const wx::Hour*> list;
  for (const wx::Hour& h : hours) list.push_back(&h);
  return wx::spanCondition(list);
}

widgets::mvg::Departure departure(const char* line, const char* destination, int64_t planned,
                                  bool cancelled) {
  widgets::mvg::Departure d;
  d.line = line;
  d.destination = destination;
  d.planned = planned;
  d.cancelled = cancelled;
  d.transport = widgets::mvg::TransportType::kSBahn;
  return d;
}

}  // namespace

void setUp() { core::setTimeZone(core::kDefaultTimeZone); }
void tearDown() { test_support::ignoreIfReferencesWritten(); }

// --- Sentence ---------------------------------------------------------------------

// --- The band's parts -------------------------------------------------------------

// The texts of the widgets' parts in the form these tests were written for.
std::string cancellationText(const std::vector<widgets::mvg::Section>& sections, int64_t now_s,
                             ui::Language language, std::string* shorter = nullptr,
                             std::string* longer = nullptr) {
  const widgets::Part p = widgets::mvg::bandPart(sections, {now_s, language, false});
  if (shorter != nullptr) *shorter = p.shorter;
  if (longer != nullptr) *longer = p.longer;
  return p.text;
}

std::string eventText(const cal::Occurrences& occurrences, const cal::DisplayConfig& display,
                      int64_t now_s, bool tomorrow, ui::Language language,
                      std::string* shorter = nullptr, std::string* longer = nullptr,
                      std::string* shortest = nullptr) {
  const widgets::Part p = cal::bandPart(occurrences, display, {now_s, language, tomorrow});
  if (shorter != nullptr) *shorter = p.shorter;
  if (longer != nullptr) *longer = p.longer;
  if (shortest != nullptr) *shortest = p.shortest;
  return p.text;
}

std::string trafficText(const widgets::route::Trip& trip, ui::Language language,
                        std::string* shorter = nullptr, std::string* longer = nullptr,
                        std::string* shortest = nullptr) {
  const widgets::Part p = widgets::route::bandPart(trip, {0, language, false});
  if (shorter != nullptr) *shorter = p.shorter;
  if (longer != nullptr) *longer = p.longer;
  if (shortest != nullptr) *shortest = p.shortest;
  return p.text;
}

// The band's data as these tests give it: besides the picture and the notice
// what the sources have and whether their switch "widgets.<id>.band" is on;
// bandData() gathers the parts as BandView does.
struct Band : br::BandData {
  bool weather_sentence = true;
  const std::vector<widgets::mvg::Section>* departures = nullptr;
  bool departures_sentence = true;
  const cal::Occurrences* events = nullptr;
  cal::DisplayConfig event_display;
  bool event_sentence = true;
  const widgets::route::Trip* trip = nullptr;
  bool traffic_sentence = true;
};

br::BandData bandData(const widgets::DrawContext& context, const Band& b) {
  br::BandData data = b;
  const widgets::BandContext band =
      br::bandContext(context, b.weather_sentence ? b.forecast : nullptr);
  if (b.forecast != nullptr && b.weather_sentence) {
    data.parts.push_back(br::weatherPart(*b.forecast, band));
  }
  if (b.departures != nullptr && b.departures_sentence) {
    data.parts.push_back(widgets::mvg::bandPart(*b.departures, band));
  }
  if (b.events != nullptr && b.event_sentence) {
    data.parts.push_back(cal::bandPart(*b.events, b.event_display, band));
  }
  if (b.trip != nullptr && b.traffic_sentence) {
    data.parts.push_back(widgets::route::bandPart(*b.trip, band));
  }
  return data;
}

std::string bandSentence(const widgets::DrawContext& context, const Band& band) {
  return br::bandSentence(context, bandData(context, band));
}

void drawBand(ui::Canvas& canvas, const widgets::DrawContext& context, const Band& band) {
  br::drawBand(canvas, context, bandData(context, band));
}

std::vector<widgets::Part> sentenceParts(const widgets::DrawContext& context, const Band& band) {
  return br::sentenceParts(context, bandData(context, band));
}

void test_greeting_by_time_of_day() {
  TEST_ASSERT_TRUE(br::greetingFor(0) == br::Greeting::kNight);
  TEST_ASSERT_TRUE(br::greetingFor(3) == br::Greeting::kNight);
  TEST_ASSERT_TRUE(br::greetingFor(4) == br::Greeting::kMorning);
  TEST_ASSERT_TRUE(br::greetingFor(5) == br::Greeting::kMorning);
  TEST_ASSERT_TRUE(br::greetingFor(10) == br::Greeting::kMorning);
  TEST_ASSERT_TRUE(br::greetingFor(11) == br::Greeting::kDay);
  TEST_ASSERT_TRUE(br::greetingFor(17) == br::Greeting::kDay);
  TEST_ASSERT_TRUE(br::greetingFor(18) == br::Greeting::kEvening);
  TEST_ASSERT_TRUE(br::greetingFor(23) == br::Greeting::kEvening);
  TEST_ASSERT_EQUAL_STRING("Guten Abend.",
                           br::greetingText(br::Greeting::kEvening, ui::Language::kGerman));
  TEST_ASSERT_EQUAL_STRING("Good afternoon.",
                           br::greetingText(br::Greeting::kDay, ui::Language::kEnglish));
}

// Wordings of the morning (before 11 h): the whole day. 2026-10-20 picks
// the first of three wordings in the morning, the second in the afternoon
// and the third in the evening.
void test_morning_sentence() {
  const auto temps = course(7, 14);
  const std::string nb = "\u00a0";
  TEST_ASSERT_EQUAL_STRING(
      ("Heute wird es sonnig, bis" + nb + "14°.").c_str(),
      text(forecast(temps, {0}, Condition::kRain, Condition::kClear), kMorning).c_str());
  // Below 30 %: dry; the hours give the weather word.
  TEST_ASSERT_EQUAL_STRING(("Heute bewölkt, aber trocken, bis" + nb + "14°.").c_str(),
                           text(forecast(temps, rainFrom(14, 29)), kMorning).c_str());
  // 30-69 %: maybe.
  TEST_ASSERT_EQUAL_STRING(
      ("Meist bewölkt, ab 14" + nb + "Uhr vielleicht Regen. Bis" + nb + "14°.").c_str(),
      text(forecast(temps, rainFrom(14, 30), Condition::kRain), kMorning).c_str());
  // From 70 %: rain and the umbrella; the first hour of 70 % counts even if
  // a "maybe" comes earlier.
  std::vector<int> rain = rainFrom(12, 40);
  for (int h = 16; h < 24; h++) rain[h] = 80;
  TEST_ASSERT_EQUAL_STRING(
      ("Erst trocken, ab 16" + nb + "Uhr Regen – Schirm mit. Bis" + nb + "14°.").c_str(),
      text(forecast(temps, rain, Condition::kRain, Condition::kRain), kMorning).c_str());
  // Raining now: all day, or until it stops.
  TEST_ASSERT_EQUAL_STRING(
      ("Heute regnet es den ganzen Tag – Schirm mit. Höchstens" + nb + "14°.").c_str(),
      text(forecast(temps, rainFrom(0, 90), Condition::kRain), kMorning).c_str());
  std::vector<int> until_noon(24, 0);
  for (int h = 0; h < 12; h++) until_noon[h] = 90;
  TEST_ASSERT_EQUAL_STRING(
      ("Es regnet bis etwa 12" + nb + "Uhr – Schirm mit. Bis" + nb + "14°.").c_str(),
      text(forecast(temps, until_noon, Condition::kRain), kMorning).c_str());
  // Hours that have passed do not count.
  std::vector<int> night(24, 0);
  for (int h = 0; h < 6; h++) night[h] = 90;
  TEST_ASSERT_EQUAL_STRING(("Heute bewölkt, aber trocken, bis" + nb + "14°.").c_str(),
                           text(forecast(temps, night), kMorning).c_str());
}

void test_snow_thunder_heat_and_english() {
  const std::string nb = "\u00a0";
  // Snow: the temperature at its start, and the warning of ice.
  TEST_ASSERT_EQUAL_STRING(
      ("Ab 15" + nb + "Uhr schneit es, um" + nb + "1° – es kann glatt werden.").c_str(),
      text(forecast(course(-4, 1), rainFrom(15, 75), Condition::kSnow, Condition::kSnow), kMorning)
          .c_str());
  const wx::Forecast storm = forecast(course(19, 33), rainFrom(17, 70), Condition::kThunder);
  TEST_ASSERT_EQUAL_STRING(
      ("Ab 17" + nb + "Uhr Gewitter – Schirm mit. Heiß, bis" + nb + "33°.").c_str(),
      text(storm, kMorning).c_str());
  TEST_ASSERT_TRUE(br::summarize(storm, kMorning).picture == ui::WeatherIcon::kThunder);
  TEST_ASSERT_EQUAL_STRING("Thunderstorms from 17:00 – take an umbrella. Hot, up to 33°.",
                           text(storm, kMorning, ui::Language::kEnglish).c_str());
  TEST_ASSERT_EQUAL_STRING(
      ("Sonnig und heiß, bis" + nb + "33°.").c_str(),
      text(forecast(course(19, 33), {0}, Condition::kOvercast, Condition::kClear), kMorning)
          .c_str());
}

// The warning of ice is part of the weather sentence, not a sentence of its
// own (2026-11-26): "Es schneit – es kann glatt werden." A sentence that has a
// dash already gets a comma.
void test_slippery_joins_the_sentence() {
  const std::string nb = "\u00a0";
  const auto en = ui::Language::kEnglish;
  const int64_t noon = kMidnight + 13 * 3600;
  const wx::Forecast snow =
      forecast(course(-4, 1), rainFrom(15, 75), Condition::kSnow, Condition::kSnow);
  const wx::Forecast cold_rain_all_day = forecast(course(-4, 1), rainFrom(0, 90), Condition::kRain);
  const wx::Forecast cold_rain = forecast(course(-4, 1), rainFrom(15, 75), Condition::kRain);
  const wx::Forecast afternoon_snow =
      forecast(course(-4, 1), rainFrom(16, 75), Condition::kSnow, Condition::kSnow);

  // Snow: one sentence with a dash.
  TEST_ASSERT_EQUAL_STRING("Snow from 15:00, around 1° – it may be slippery.",
                           text(snow, kMorning, en).c_str());
  TEST_ASSERT_EQUAL_STRING(
      ("Ab 16" + nb + "Uhr schneit es – es kann glatt werden. Am Abend" + nb + "-1°.").c_str(),
      text(afternoon_snow, noon).c_str());
  TEST_ASSERT_EQUAL_STRING("Snow from 16:00 – it may be slippery. -1° in the evening.",
                           text(afternoon_snow, noon, en).c_str());
  // Cold rain: the sentence has a dash already ("– Schirm mit"), so a comma.
  TEST_ASSERT_EQUAL_STRING(
      ("Heute regnet es den ganzen Tag – Schirm mit, es kann glatt werden. Höchstens" + nb + "1°.")
          .c_str(),
      text(cold_rain_all_day, kMorning).c_str());
  TEST_ASSERT_EQUAL_STRING("Rain all day – take an umbrella, and it may be slippery. At most 1°.",
                           text(cold_rain_all_day, kMorning, en).c_str());
  TEST_ASSERT_EQUAL_STRING(("Erst trocken, ab 15" + nb +
                            "Uhr Regen – Schirm mit, es kann glatt werden. Bis" + nb + "1°.")
                               .c_str(),
                           text(cold_rain, kMorning).c_str());
  TEST_ASSERT_EQUAL_STRING(
      ("Ab 15" + nb + "Uhr regnet es – Schirm mit, es kann glatt werden. Am Abend" + nb + "-1°.")
          .c_str(),
      text(cold_rain, noon).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Rain from 15:00 – take an umbrella, and it may be slippery. -1° in the evening.",
      text(cold_rain, noon, en).c_str());
  // Never a sentence of its own.
  for (const wx::Forecast* f : {&snow, &cold_rain_all_day, &cold_rain, &afternoon_snow}) {
    for (const int64_t now : {kMorning, noon}) {
      TEST_ASSERT_TRUE(text(*f, now).find(". Es kann glatt") == std::string::npos);
      TEST_ASSERT_TRUE(text(*f, now, en).find(". It may be") == std::string::npos);
    }
  }
}

// The warning of ice: only when it is likely wet and a wet
// hour of the span is at 1° or below, the same for every kind of
// precipitation; the kind in the sentence stays the one of the daily code.
void test_slippery_only_when_cold() {
  const std::string nb = "\u00a0";
  const auto en = ui::Language::kEnglish;
  const int64_t evening = kMidnight + 20 * 3600 + 15 * 60;
  // Tomorrow: wet from 9 h with the condition `c` (daily code too) at `degrees`.
  const auto tomorrowAt = [](Condition c, float degrees) {
    wx::Forecast f = forecast(course(7, 14), {0});
    f.days[1].condition = c;
    std::vector<int> rain(24, 0);
    for (int h = 9; h < 24; h++) rain[h] = 80;
    addTomorrow(f, rain, {c});
    for (wx::Hour& h : f.hours) {
      if (h.time >= kMidnight + kDay) h.temperature = degrees;
    }
    return f;
  };
  // Snow no longer warns by itself.
  TEST_ASSERT_EQUAL_STRING(("Morgen ab 9" + nb + "Uhr Schnee. Höchstens" + nb + "13°.").c_str(),
                           text(tomorrowAt(Condition::kSnow, 3), evening).c_str());
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ab 9" + nb + "Uhr Schnee – es kann glatt werden. Höchstens" + nb + "13°.").c_str(),
      text(tomorrowAt(Condition::kSnow, 0), evening).c_str());
  TEST_ASSERT_EQUAL_STRING("Snow tomorrow from 9:00 – it may be slippery. At most 13°.",
                           text(tomorrowAt(Condition::kSnow, 0), evening, en).c_str());
  // Rain tomorrow: at 1° (as shown, 1.4° rounds to 1°) yes, at 2° no.
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ab 9" + nb + "Uhr Regen – Schirm einpacken, es kann glatt werden. Bis" + nb + "13°.")
          .c_str(),
      text(tomorrowAt(Condition::kRain, 1.4f), evening).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Rain tomorrow from 9:00 – pack an umbrella, and it may be slippery. Up to 13°.",
      text(tomorrowAt(Condition::kRain, 1), evening, en).c_str());
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ab 9" + nb + "Uhr Regen – Schirm einpacken. Bis" + nb + "13°.").c_str(),
      text(tomorrowAt(Condition::kRain, 2), evening).c_str());
  // Sleet: freezing rain (code 66) and hours of rain and snow mixed.
  const Condition freezing = wx::conditionFromWmo(66);
  TEST_ASSERT_TRUE(text(tomorrowAt(freezing, 1), evening).find("glatt") != std::string::npos);
  TEST_ASSERT_TRUE(text(tomorrowAt(freezing, 3), evening).find("glatt") == std::string::npos);
  for (const float degrees : {1.0f, 3.0f}) {
    wx::Forecast mixed = tomorrowAt(Condition::kRain, degrees);
    for (wx::Hour& h : mixed.hours) {
      if (h.time >= kMidnight + kDay && (h.time / 3600) % 2 == 0) h.condition = Condition::kSnow;
    }
    TEST_ASSERT_EQUAL(degrees <= 1, text(mixed, evening).find("glatt") != std::string::npos);
  }
  // Today: the coldest wet hour counts, not the first (3° at 14 h, 0° later).
  std::vector<float> temps(24, 3.0f);
  for (int h = 18; h < 24; h++) temps[h] = 0.0f;
  const wx::Forecast later_cold = forecast(temps, rainFrom(14, 80), Condition::kRain);
  TEST_ASSERT_EQUAL_STRING(("Erst trocken, ab 14" + nb +
                            "Uhr Regen – Schirm mit, es kann glatt werden. Bis" + nb + "3°.")
                               .c_str(),
                           text(later_cold, kMorning).c_str());
  // Snow today at 3°: no warning.
  const wx::Forecast mild_snow =
      forecast(std::vector<float>(24, 3.0f), rainFrom(15, 75), Condition::kSnow, Condition::kSnow);
  TEST_ASSERT_EQUAL_STRING(("Ab 15" + nb + "Uhr schneit es, um" + nb + "3°.").c_str(),
                           text(mild_snow, kMorning).c_str());
  // Rain, then snow (forecast of 2026-12-11): the daily code is snow showers, but
  // it rains in the morning at 5°; snow from 19 h at 1°.
  wx::Forecast change = forecast(course(7, 14), {0});
  change.days[1].condition = Condition::kSnow;
  std::vector<int> wet(24, 0);
  std::vector<Condition> kinds(24, Condition::kOvercast);
  for (int h = 0; h <= 8; h++) wet[h] = 95, kinds[h] = Condition::kRain;
  for (int h = 19; h <= 21; h++) wet[h] = 50, kinds[h] = Condition::kSnow;
  addTomorrow(change, wet, kinds);
  for (wx::Hour& h : change.hours) {
    if (h.time >= kMidnight + kDay)
      h.temperature = h.time >= kMidnight + kDay + 17 * 3600 ? 0.9f : 5;
  }
  TEST_ASSERT_EQUAL_STRING(("Morgen früh Regen – Schirm einpacken. Ab 19" + nb +
                            "Uhr Schnee – es kann glatt werden. Bis" + nb + "13°.")
                               .c_str(),
                           text(change, evening).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Rain early tomorrow – pack an umbrella. Snow from 19:00 – it may be slippery. Up to 13°.",
      text(change, evening, en).c_str());
  // Two sentences take most of the band: a compact form after the shorter
  // one, so a cancellation or a notice still fits.
  const widgets::Part part = br::weatherPart(change, {evening, ui::Language::kGerman, true});
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen früh Regen, ab 19" + nb + "Uhr Schnee – es kann glatt werden.").c_str(),
      part.shortest.c_str());
  TEST_ASSERT_FALSE(part.cut);
  // Snow from the first wet hour: as before.
  TEST_ASSERT_EQUAL_STRING(("Morgen ab 9" + nb + "Uhr Schnee. Höchstens" + nb + "13°.").c_str(),
                           text(tomorrowAt(Condition::kSnow, 3), evening).c_str());
  // Only when likely: a "maybe" at 0° stays without it.
  const wx::Forecast maybe =
      forecast(std::vector<float>(24, 0.0f), rainFrom(14, 40), Condition::kRain);
  TEST_ASSERT_TRUE(text(maybe, kMorning).find("glatt") == std::string::npos);
}

// 11-18 h: the afternoon and the evening (temperature at 20 h).
void test_afternoon_sentence() {
  const auto temps = course(7, 14);  // 12° at 20 h
  const std::string nb = "\u00a0";
  const int64_t noon = kMidnight + 13 * 3600;
  TEST_ASSERT_EQUAL_STRING(
      ("Sonnig bis zum Abend, dann" + nb + "12°.").c_str(),
      text(forecast(temps, {0}, Condition::kRain, Condition::kClear), noon).c_str());
  std::vector<int> rain(24, 0);
  for (int h = 16; h < 24; h++) rain[h] = 85;
  TEST_ASSERT_EQUAL_STRING(
      ("Ab 16" + nb + "Uhr regnet es – Schirm mit. Am Abend" + nb + "12°.").c_str(),
      text(forecast(temps, rain, Condition::kRain), noon).c_str());
  std::vector<int> stops(24, 0);
  for (int h = 0; h < 17; h++) stops[h] = 90;
  TEST_ASSERT_EQUAL_STRING(
      ("Es regnet noch bis etwa 17" + nb + "Uhr, danach trocken. Am Abend" + nb + "12°.").c_str(),
      text(forecast(temps, stops, Condition::kRain), noon).c_str());
  // A thunderstorm that ends says so, as in the morning.
  TEST_ASSERT_EQUAL_STRING(
      ("Gewitter bis etwa 17" + nb + "Uhr, danach trocken. Am Abend" + nb + "12°.").c_str(),
      text(forecast(temps, stops, Condition::kThunder), noon).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Thunderstorms until about 17:00, then dry. 12° in the evening.",
      text(forecast(temps, stops, Condition::kThunder), noon, ui::Language::kEnglish).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Maybe rain from 16:00. 12° in the evening.",
      text(forecast(temps, rainFrom(16, 40), Condition::kRain), noon, ui::Language::kEnglish)
          .c_str());
}

// From 18 h: tomorrow.
void test_evening_sentence() {
  const std::string nb = "\u00a0";
  const int64_t evening = kMidnight + 20 * 3600 + 15 * 60;
  // Without hours of tomorrow: the daily code (partly cloudy), 7-13°.
  wx::Forecast f = forecast(course(7, 14), {0});
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ein trockener Tag mit Sonne und Wolken, bis" + nb + "13°.").c_str(),
      text(f, evening).c_str());
  // A big change of the high.
  f.days[1].high = 5;
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen wird es deutlich kälter: höchstens" + nb + "5°, wolkig.").c_str(),
      text(f, evening).c_str());
  TEST_ASSERT_EQUAL_STRING("Much colder tomorrow: at most 5°, partly cloudy.",
                           text(f, evening, ui::Language::kEnglish).c_str());
  // Fog in the morning (daily code fog), then sun.
  wx::Forecast fog = forecast(course(7, 14), {0});
  fog.days[1].condition = Condition::kFog;
  std::vector<Condition> sky(24, Condition::kClear);
  for (int h = 0; h <= 10; h++) sky[h] = Condition::kFog;
  addTomorrow(fog, {0}, sky);
  TEST_ASSERT_EQUAL_STRING(("Morgen früh Nebel, später sonnig, bis" + nb + "13°.").c_str(),
                           text(fog, evening).c_str());
  // Rain from 10 h (daily code rain: the umbrella in the column).
  wx::Forecast wet = forecast(course(7, 14), {0});
  wet.days[1].condition = Condition::kRain;
  std::vector<int> rain(24, 0);
  for (int h = 10; h < 24; h++) rain[h] = 80;
  addTomorrow(wet, rain, {Condition::kRain});
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ab 10" + nb + "Uhr Regen – Schirm einpacken. Bis" + nb + "13°.").c_str(),
      text(wet, evening).c_str());
  // The shorter form leaves the temperature out.
  std::string shorter;
  br::weatherSentence(wet, evening, ui::Language::kGerman, &shorter);
  TEST_ASSERT_EQUAL_STRING(("Morgen ab 10" + nb + "Uhr Regen – Schirm einpacken.").c_str(),
                           shorter.c_str());
}

// The symbol of a day from its hours (2026-10-26).
void test_day_symbol() {
  using C = Condition;
  // One hour of a thunderstorm is enough.
  TEST_ASSERT_TRUE(span({hour(C::kClear), hour(C::kThunder, 0.2f)}) == C::kThunder);
  // Precipitation: 1 mm in all, or 3 hours with 0.1 mm or more.
  TEST_ASSERT_TRUE(span({hour(C::kClear), hour(C::kRain, 1.0f), hour(C::kClear)}) == C::kRain);
  TEST_ASSERT_TRUE(span({hour(C::kClear), hour(C::kShowers, 0.4f), hour(C::kShowers, 0.4f),
                         hour(C::kClear), hour(C::kClear)}) == C::kClear);
  TEST_ASSERT_TRUE(span({hour(C::kDrizzle, 0.1f), hour(C::kDrizzle, 0.1f),
                         hour(C::kDrizzle, 0.1f)}) == C::kRain);
  TEST_ASSERT_TRUE(span({hour(C::kSnow, 0.5f), hour(C::kSnow, 0.5f), hour(C::kRain, 0.5f)}) ==
                   C::kSnow);
  // Fog only in at least half of the hours.
  TEST_ASSERT_TRUE(span({hour(C::kFog), hour(C::kFog), hour(C::kClear), hour(C::kClear)}) ==
                   C::kFog);
  TEST_ASSERT_TRUE(span({hour(C::kFog), hour(C::kClear), hour(C::kClear)}) == C::kClear);
  // The most frequent; the cloudier one on a tie.
  TEST_ASSERT_TRUE(span({hour(C::kOvercast), hour(C::kPartlyCloudy)}) == C::kOvercast);
  TEST_ASSERT_TRUE(span({hour(C::kMainlyClear), hour(C::kPartlyCloudy), hour(C::kClear)}) ==
                   C::kPartlyCloudy);
  // Partly cloudy with sunshine in 70 % of the time: clear.
  TEST_ASSERT_TRUE(span({hour(C::kMainlyClear, 0, 3000), hour(C::kPartlyCloudy, 0, 2400)}) ==
                   C::kClear);
  TEST_ASSERT_TRUE(span({hour(C::kMainlyClear, 0, 1800), hour(C::kPartlyCloudy, 0, 2400)}) ==
                   C::kPartlyCloudy);
  TEST_ASSERT_TRUE(span({}) == C::kUnknown);

  // The case that led to the rules (a forecast of 2026-10-27): the daily
  // code is "overcast" (fog in an earlier forecast) because of the night;
  // from 8 to 18 h it is mainly clear. The symbol is the sun.
  wx::Forecast f = forecast(course(6, 16), {0});
  f.hours.clear();
  const int codes[] = {3, 3, 3, 3, 3, 3, 3, 3, 2, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 3, 45, 45};
  for (int h = 0; h < 24; h++) {
    wx::Hour x;
    x.time = kMidnight + h * 3600;
    x.condition = wx::conditionFromWmo(codes[h]);
    x.day = h >= 8 && h <= 17;
    x.sunshine = h >= 9 && h <= 17 ? 3600 : 0;
    f.hours.push_back(x);
  }
  f.days[0].condition = Condition::kFog;
  TEST_ASSERT_TRUE(wx::dayCondition(f, f.days[0]) == Condition::kClear);
  // Without the hours of a day: its daily code.
  TEST_ASSERT_TRUE(wx::dayCondition(f, f.days[1]) == f.days[1].condition);
}

// Symbol and sentence follow the same hours and never contradict each other
// (2026-10-28).
void test_symbol_and_sentence_agree() {
  const auto temps = course(7, 14);
  const std::string nb = "\u00a0";
  // Daylight from 8 to 17 h: sun in the morning, cloud from 12 h on. At 13 h
  // the picture and the sentence talk about the rest of the day: cloudy.
  wx::Forecast f = forecast(temps, {0}, Condition::kClear, Condition::kClear);
  for (int h = 0; h < 24; h++) {
    f.hours[h].day = h >= 8 && h <= 17;
    f.hours[h].condition = h < 12 ? Condition::kClear : Condition::kOvercast;
  }
  const int64_t noon = kMidnight + 13 * 3600;
  TEST_ASSERT_TRUE(br::summarize(f, noon).picture == ui::WeatherIcon::kCloudy);
  const std::string afternoon = text(f, noon);
  TEST_ASSERT_TRUE_MESSAGE(afternoon.find("sonn") == std::string::npos, afternoon.c_str());
  TEST_ASSERT_TRUE_MESSAGE(afternoon.find("grau") != std::string::npos ||
                               afternoon.find("ewölkt") != std::string::npos ||
                               afternoon.find("Wolken") != std::string::npos,
                           afternoon.c_str());
  // In the morning both talk about the whole day: 4 clear, 6 cloudy hours.
  TEST_ASSERT_TRUE(br::summarize(f, kMorning).picture == ui::WeatherIcon::kCloudy);
  // Rain by amount (3 hours with 0.4 mm) while every hour has a probability
  // below 30 %: the symbol of the day is rain, so the sentence is not dry.
  wx::Forecast wet = forecast(temps, {0}, Condition::kClear, Condition::kClear);
  for (int h = 0; h < 24; h++) wet.hours[h].day = h >= 8 && h <= 17;
  for (int h = 10; h < 13; h++) {
    wet.hours[h].precipitation = 0.4f;
    wet.hours[h].condition = Condition::kRain;
  }
  wet.days[0].condition = Condition::kClear;
  TEST_ASSERT_TRUE(wx::dayCondition(wet, wet.days[0]) == Condition::kRain);
  TEST_ASSERT_EQUAL_STRING(
      ("Meist bewölkt, ab 10" + nb + "Uhr vielleicht Regen. Bis" + nb + "14°.").c_str(),
      text(wet, kMorning).c_str());
  // Without the wet hours the symbol would be dry and so is the sentence.
  for (int h = 10; h < 13; h++) wet.hours[h].precipitation = 0.0f;
  TEST_ASSERT_TRUE(wx::dayCondition(wet, wet.days[0]) != Condition::kRain);
  TEST_ASSERT_TRUE(text(wet, kMorning).find("Regen") == std::string::npos);
}

// The band picture by daylight (2026-10-28): from sunrise to sunset the
// weather of the rest of the daylight hours, at night the weather of now.
void test_band_picture_by_daylight() {
  const auto temps = course(7, 14);
  // Daylight from 8 to 17 h; clear until 13 h, overcast from 14 h on.
  auto make = [&](bool day_now, Condition now_condition) {
    wx::Forecast f = forecast(temps, {0}, Condition::kClear, now_condition, kMidnight, day_now);
    for (int h = 0; h < 24; h++) {
      f.hours[h].day = h >= 8 && h <= 17;
      f.hours[h].condition = h <= 13 ? Condition::kClear : Condition::kOvercast;
    }
    return f;
  };
  const wx::Forecast day = make(true, Condition::kClear);
  // 9 h: rest of the day has 5 clear and 4 overcast hours; 15 h: overcast only.
  TEST_ASSERT_TRUE(br::summarize(day, kMidnight + 9 * 3600).picture == ui::WeatherIcon::kSun);
  TEST_ASSERT_TRUE(br::summarize(day, kMidnight + 15 * 3600).picture == ui::WeatherIcon::kCloudy);
  // At night (the API says it is no day): the weather of now with the moon,
  // whatever the daylight hours of the day look like.
  const wx::Forecast night = make(false, Condition::kClear);
  TEST_ASSERT_TRUE(br::summarize(night, kMidnight + 6 * 3600).picture == ui::WeatherIcon::kMoon);
  TEST_ASSERT_TRUE(br::summarize(night, kMidnight + 20 * 3600).picture == ui::WeatherIcon::kMoon);
  const wx::Forecast foggy = make(false, Condition::kFog);
  TEST_ASSERT_TRUE(br::summarize(foggy, kMidnight + 20 * 3600).picture == ui::WeatherIcon::kFog);
}

void test_picture_follows_the_weather_of_now() {
  const auto temps = course(7, 14);
  // Rain only possible: no umbrella, a cloud.
  TEST_ASSERT_TRUE(
      br::summarize(forecast(temps, rainFrom(14, 50), Condition::kRain, Condition::kRain), kMorning)
          .picture == ui::WeatherIcon::kCloudy);
  std::vector<int> rain = rainFrom(16, 80);
  TEST_ASSERT_TRUE(br::summarize(forecast(temps, rain, Condition::kRain), kMorning).picture ==
                   ui::WeatherIcon::kRain);  // umbrella
  const wx::Forecast clear = forecast(temps, {0}, Condition::kOvercast, Condition::kClear);
  TEST_ASSERT_TRUE(br::summarize(clear, kMorning).picture == ui::WeatherIcon::kSun);
  TEST_ASSERT_EQUAL_STRING(
      "10°", br::nowText(br::summarize(clear, kMorning), ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "10°", br::nowText(br::summarize(clear, kMorning), ui::Language::kEnglish).c_str());
  // Clear night: the moon (the weather of now, not of tomorrow).
  TEST_ASSERT_TRUE(
      br::summarize(forecast(temps, {0}, Condition::kOvercast, Condition::kClear, kMidnight, false),
                    kMidnight + 21 * 3600)
          .picture == ui::WeatherIcon::kMoon);
  // Without values for today: nothing.
  TEST_ASSERT_FALSE(br::summarize(forecast(temps, {0}), kMidnight + 4 * kDay + 3600).valid);
  TEST_ASSERT_EQUAL_STRING("", text(forecast(temps, {0}), kMidnight + 4 * kDay + 3600).c_str());
}

// --- Weather chart ------------------------------------------------------------------

wx::Forecast savedForecast(const char* fixture);

// The curve from 8 px below the room for the labels down
// to 8 px above the dotted line of the days; four labels on S, six on L.
void checkChart(const wx::Forecast& f, const char* name, int width = 214,
                wx::ChartPoints points = wx::ChartPoints::kFour) {
  const wx::ColumnChart chart = wx::columnChart(f, kMorning, width, points);
  TEST_ASSERT_FALSE_MESSAGE(chart.curve.empty(), name);
  TEST_ASSERT_EQUAL_INT_MESSAGE(ui::kColumnTitleBaseline + 60, chart.curve_top, name);
  TEST_ASSERT_EQUAL_INT_MESSAGE(ui::kColumnTitleBaseline + 122, chart.curve_bottom, name);
  for (const auto& p : chart.curve) {
    TEST_ASSERT_TRUE_MESSAGE(p.y >= chart.curve_top, name);
    TEST_ASSERT_TRUE_MESSAGE(p.y <= chart.curve_bottom, name);
    TEST_ASSERT_TRUE_MESSAGE(p.x >= 0 && p.x < width, name);
  }
  const bool four = points == wx::ChartPoints::kFour;
  const std::vector<int> hours =
      four ? std::vector<int>{5, 10, 15, 20} : std::vector<int>{2, 6, 10, 14, 18, 22};
  TEST_ASSERT_EQUAL_size_t_MESSAGE(hours.size(), chart.labels.size(), name);
  const int gx0 = (width - 24 * chart.pitch) / 2;
  for (size_t i = 0; i < chart.labels.size(); i++) {
    const auto& l = chart.labels[i];
    TEST_ASSERT_EQUAL_INT_MESSAGE(hours[i], l.hour, name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(gx0 + hours[i] * chart.pitch, l.point_x, name);
    TEST_ASSERT_EQUAL_INT_MESSAGE(std::clamp(l.point_x, 15, width - 15), l.x, name);
    TEST_ASSERT_TRUE_MESSAGE(l.y >= chart.curve_top && l.y <= chart.curve_bottom, name);
    // Symbol above the temperature, never into the title.
    TEST_ASSERT_TRUE_MESSAGE(wx::ColumnChart::iconTop(l) >= ui::kColumnTitleBaseline + 6, name);
    TEST_ASSERT_TRUE_MESSAGE(l.x - wx::kChartIconSize / 2 >= 0, name);
    TEST_ASSERT_TRUE_MESSAGE(l.x + wx::kChartIconSize / 2 <= width, name);
  }
}

std::vector<wx::Forecast> extremes() {
  std::vector<int> midday(24, 0);
  for (int h = 10; h < 16; h++) midday[h] = 100;
  return {
      forecast(course(-15, -5), rainFrom(0, 100), Condition::kSnow, Condition::kSnow),    // frost
      forecast(course(30, 38), rainFrom(0, 0), Condition::kOvercast, Condition::kClear),  // heat
      forecast(std::vector<float>(24, 12.4f), rainFrom(0, 50)),                           // flat
      forecast(course(-2, 25), midday, Condition::kThunder, Condition::kThunder),         // jump
  };
}

void test_chart_geometry() {
  const char* names[] = {"frost", "heat", "flat", "jump"};
  const auto list = extremes();
  for (size_t i = 0; i < list.size(); i++) {
    for (int width : {214, 232, 240}) checkChart(list[i], names[i], width);
    checkChart(list[i], names[i], 367, wx::ChartPoints::kSix);
  }
  // The whole day 0-24 h on all steps: 10 spline points between two hours.
  const wx::ColumnChart s = wx::columnChart(list[1], kMorning, 214);
  TEST_ASSERT_EQUAL_INT(8, s.pitch);  // (214 - 12) / 24
  TEST_ASSERT_TRUE(s.curve.front().x == 11);
  TEST_ASSERT_EQUAL_size_t(23 * 10 + 1, s.curve.size());  // 0-23 h in the fixture
  const wx::ColumnChart l = wx::columnChart(list[1], kMorning, 367, wx::ChartPoints::kSix);
  TEST_ASSERT_EQUAL_INT(14, l.pitch);  // (367 - 12) / 24
  TEST_ASSERT_EQUAL_INT(15 + 22 * 14, l.labels.back().point_x);
  // A flat day stays flat: 1 degree is at most an eighth of the height.
  const wx::ColumnChart flat =
      wx::columnChart(forecast(course(12, 13), rainFrom(0, 0)), kMorning, 214);
  double top = 1e9, bottom = -1e9;
  for (const auto& p : flat.curve) {
    top = std::min(top, p.y);
    bottom = std::max(bottom, p.y);
  }
  TEST_ASSERT_TRUE(bottom - top <= (flat.curve_bottom - flat.curve_top) / 8.0 + 1);
  // Small differences look small (2026-11-24, at least 15 degrees): a winter
  // day from -3 to +3 degrees fills less than half of the height, a day of
  // 15 degrees all of it.
  auto filled = [](const wx::ColumnChart& c) {
    double hi = 1e9, lo = -1e9;
    for (const auto& p : c.curve) {
      hi = std::min(hi, p.y);
      lo = std::max(lo, p.y);
    }
    return (lo - hi) / (c.curve_bottom - c.curve_top);
  };
  const double winter =
      filled(wx::columnChart(forecast(course(-3, 3), rainFrom(0, 0)), kMorning, 214));
  TEST_ASSERT_TRUE(winter > 0.3 && winter < 0.5);
  TEST_ASSERT_TRUE(
      filled(wx::columnChart(forecast(course(14, 29), rainFrom(0, 0)), kMorning, 214)) > 0.95);
}

// Now on the curve: x of now, y from the curve; -1 if now is
// not within the curve of today.
void test_chart_now() {
  const wx::Forecast f = forecast(course(4, 12), rainFrom(0, 0));
  const wx::ColumnChart chart = wx::columnChart(f, kMorning, 214);  // 07:42
  TEST_ASSERT_TRUE(std::abs(chart.now_x - (11 + 7.7 * 8)) < 0.001);
  double y = -1;
  for (size_t i = 0; i + 1 < chart.curve.size(); i++) {
    if (chart.curve[i].x <= chart.now_x && chart.curve[i + 1].x >= chart.now_x) {
      y = chart.curve[i].y;
    }
  }
  TEST_ASSERT_TRUE(std::abs(chart.now_y - y) <= 1.0);
  const wx::ColumnChart l = wx::columnChart(f, kMorning, 367, wx::ChartPoints::kSix);
  TEST_ASSERT_TRUE(std::abs(l.now_x - (15 + 7.7 * 14)) < 0.001);
  // Without a valid time, or before the first hour of the curve: no dot.
  TEST_ASSERT_TRUE(wx::columnChart(f, 0, 214).now_x < 0);
  wx::Forecast later = f;
  later.hours.erase(later.hours.begin(), later.hours.begin() + 10);  // from 10 h
  const wx::ColumnChart from10 = wx::columnChart(later, kMorning, 214);
  TEST_ASSERT_FALSE(from10.curve.empty());
  TEST_ASSERT_TRUE(from10.now_x < 0);
  TEST_ASSERT_TRUE(wx::columnChart(later, kMidnight + 12 * 3600, 214).now_x > 0);
}

// The symbols at the points: spanIcon() of the hours around, by night the
// moon.
void test_chart_symbols() {
  const wx::Forecast clear =
      forecast(course(4, 12), rainFrom(0, 0), Condition::kClear, Condition::kClear);
  const wx::ColumnChart chart = wx::columnChart(clear, kMorning, 214);
  TEST_ASSERT_TRUE(chart.labels[0].icon == ui::WeatherIcon::kMoon);  // 5 h
  TEST_ASSERT_TRUE(chart.labels[1].icon == ui::WeatherIcon::kSun);   // 10 h
  TEST_ASSERT_TRUE(chart.labels[3].icon == ui::WeatherIcon::kMoon);  // 20 h
  // Rain from 14 h: the point of 15 h shows rain.
  const wx::Forecast wet =
      forecast(course(4, 12), rainFrom(14, 80), Condition::kRain, Condition::kClear);
  const wx::ColumnChart rain = wx::columnChart(wet, kMorning, 214);
  TEST_ASSERT_TRUE(rain.labels[2].icon != ui::WeatherIcon::kSun);
  TEST_ASSERT_TRUE(rain.labels[1].icon == ui::WeatherIcon::kSun);
  // A real autumn evening (2026-10-20): at 20 h it is night, no sun.
  const wx::ColumnChart autumn =
      wx::columnChart(savedForecast("muenchen_20261020.json"), kMorning, 214);
  TEST_ASSERT_EQUAL_size_t(4, autumn.labels.size());
  const ui::WeatherIcon evening = autumn.labels[3].icon;
  TEST_ASSERT_TRUE(evening != ui::WeatherIcon::kSun && evening != ui::WeatherIcon::kPartlyCloudy);
  // The day the clocks go back (2026-10-25, 2 h twice): one label at 2 h,
  // at its first time.
  const wx::ColumnChart dst = wx::columnChart(savedForecast("muenchen_20261025.json"), 1792910460,
                                              367, wx::ChartPoints::kSix);
  TEST_ASSERT_EQUAL_size_t(6, dst.labels.size());
  TEST_ASSERT_EQUAL_INT(2, dst.labels[0].hour);
  TEST_ASSERT_EQUAL_INT(6, dst.labels[1].hour);
  // Showers at night (2026-11-24): no sun behind the cloud, rain of the same
  // strength (80 light, 81 moderate, 82 heavy); by day the showers stay.
  const struct {
    int code;
    ui::WeatherIcon night, day;
  } showers[] = {{80, ui::WeatherIcon::kRainLight, ui::WeatherIcon::kShowersLight},
                 {81, ui::WeatherIcon::kRain, ui::WeatherIcon::kShowersModerate},
                 {82, ui::WeatherIcon::kRainHeavy, ui::WeatherIcon::kShowers}};
  for (const auto& sh : showers) {
    wx::Forecast f = forecast(course(4, 12), rainFrom(0, 80), Condition::kShowers);
    for (wx::Hour& hour : f.hours) hour.code = static_cast<int16_t>(sh.code);
    const wx::ColumnChart c = wx::columnChart(f, kMorning, 367, wx::ChartPoints::kSix);
    TEST_ASSERT_TRUE(c.labels[0].icon == sh.night);  // 2 h
    TEST_ASSERT_TRUE(c.labels[2].icon == sh.day);    // 10 h
    TEST_ASSERT_TRUE(c.labels[5].icon == sh.night);  // 22 h
  }
}

wx::Forecast savedForecast(const char* fixture) {
  std::ifstream file(std::string("test/fixtures/weather/") + fixture, std::ios::binary);
  JsonDocument doc;
  deserializeJson(doc, file, DeserializationOption::Filter(wx::forecastFilter()));
  wx::Forecast f;
  TEST_ASSERT_TRUE(wx::parseForecast(doc, f));
  return f;
}

void test_day_parts() {
  // Step L: tomorrow in three parts from the hourly values. Morning and
  // midday dry and clear, rain from 16 h; the temperature of 8, 13 and 18 h.
  const int64_t tomorrow = kMidnight + kDay;
  const std::vector<float> temps = course(4, 12);
  wx::Forecast f = forecast(temps, rainFrom(16, 80), Condition::kRain, Condition::kClear, tomorrow);
  std::vector<wx::DayPart> parts = wx::dayParts(f, tomorrow + 12 * 3600);
  TEST_ASSERT_EQUAL_size_t(3, parts.size());
  const Condition want[] = {Condition::kClear, Condition::kClear, Condition::kRain};
  const int hours[] = {8, 13, 18};
  for (size_t i = 0; i < 3; i++) {
    TEST_ASSERT_TRUE(parts[i].known);
    TEST_ASSERT_TRUE(want[i] == parts[i].condition);
    TEST_ASSERT_EQUAL_INT(wx::displayTemperature(temps[hours[i]]), parts[i].temperature);
  }
  // Without 8 h: the mean of 6, 7, 9 and 10 h. Midday with one hour only:
  // unknown. No hours of tomorrow at all (the day of the forecast is today):
  // all unknown.
  std::vector<wx::Hour> kept;
  for (const wx::Hour& h : f.hours) {
    const int hour = static_cast<int>((h.time - tomorrow) / 3600);
    if (hour == 8 || (hour >= 11 && hour <= 14)) continue;
    kept.push_back(h);
  }
  f.hours = kept;
  parts = wx::dayParts(f, tomorrow + 12 * 3600);
  const float mean = (temps[6] + temps[7] + temps[9] + temps[10]) / 4;
  TEST_ASSERT_EQUAL_INT(wx::displayTemperature(mean), parts[0].temperature);
  TEST_ASSERT_FALSE(parts[1].known);
  TEST_ASSERT_TRUE(parts[2].known);
  for (const wx::DayPart& p : wx::dayParts(f, tomorrow + kDay + 12 * 3600)) {
    TEST_ASSERT_FALSE(p.known);
  }
}

void test_chart_curve_is_smoothed() {
  // Saved response of 2026-10-22 07:41: the curve runs through the hourly
  // values averaged with their neighbours (1-2-1); the labels show the values
  // of their hours and sit on the curve.
  constexpr int64_t kThursday = 1792647660;
  const wx::Forecast f = savedForecast("muenchen_20261022.json");
  const wx::ColumnChart chart = wx::columnChart(f, kThursday, 214);
  TEST_ASSERT_EQUAL_size_t(4, chart.labels.size());
  for (const auto& l : chart.labels) {
    for (const wx::Hour& h : f.hours) {
      core::LocalTime t;
      core::toLocalTime(h.time, t);
      if (t.day == 22 && t.hour == l.hour) {
        TEST_ASSERT_EQUAL_INT(wx::displayTemperature(h.temperature), l.temperature);
      }
    }
    bool on_curve = false;
    for (const auto& p : chart.curve) {
      on_curve = on_curve || (std::abs(p.x - l.point_x) <= 1 && std::abs(p.y - l.y) <= 1);
    }
    TEST_ASSERT_TRUE(on_curve);
  }
  // A single warm hour is softened: its point lies a quarter of the way
  // between the neighbours and the peak.
  std::vector<float> temps(24, 10);
  temps[14] = 18;
  const wx::ColumnChart peak = wx::columnChart(forecast(temps, {0}), kMorning, 214);
  for (const auto& l : peak.labels) {
    if (l.hour == 14) TEST_ASSERT_EQUAL_INT(18, l.temperature);
  }
  double top = peak.curve_bottom;
  for (const auto& p : peak.curve) top = std::min(top, p.y);
  TEST_ASSERT_TRUE(top > peak.curve_top + 1);  // not drawn up to the top any more
}

void test_preview_weather_extremes() {
  auto list = extremes();
  // A real day of steady rain (2026-10-25, 07:41): amounts of 0.1-1.1 mm.
  list.push_back(savedForecast("muenchen_20261025.json"));
  ui::Bitmap bitmap(5 * 214 + 4 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  const char* notes[] = {"Frost", "Hitze", "Flach", "Sprung", "Dauerregen"};
  for (size_t i = 0; i < list.size(); i++) {
    ui::BitmapCanvas column(bitmap, static_cast<int>(i) * 234, 0, 214, 260);
    wx::ColumnOptions options;
    options.place = notes[i];
    options.now_s = i < 4 ? kMorning : 1792910460;
    wx::drawWeatherColumn(column, list[i], options);
  }
  check(bitmap, "briefing_weather_extremes");
}

// --- Columns ------------------------------------------------------------------------

cal::Occurrences occurrences(const char* fixture, int64_t now) {
  cal::Parser parser(now - 2 * kDay, now + 10 * kDay);
  parser.feed(readFile(std::string("test/fixtures/calendar/") + fixture));
  parser.finish();
  TEST_ASSERT_TRUE(parser.valid());
  const int64_t today = cal::localDay(now);
  return cal::expandEvents(parser, today, today + 8);
}

void drawCalendar(ui::Bitmap& bitmap, int x, const char* fixture, int64_t now,
                  const char* note = "KW 43", bool alert = false,
                  const cal::DisplayConfig& display = {}) {
  ui::BitmapCanvas column(bitmap, x, 0, 214, 260);
  cal::ColumnOptions options;
  options.note = note;
  options.note_alert = alert;
  options.display = display;
  cal::drawAgendaColumn(
      column, cal::buildAgenda(occurrences(fixture, now), now, ui::Language::kGerman, display),
      options);
}

void test_preview_calendar_columns() {
  ui::Bitmap bitmap(4 * 214 + 3 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  drawCalendar(bitmap, 0, "week.ics", kMorning);                // Tuesday morning
  drawCalendar(bitmap, 234, "week.ics", kMorning + 13 * 3600);  // evening: past events stay
  drawCalendar(bitmap, 468, "busy.ics", kMorning);              // today fills the column
  drawCalendar(bitmap, 702, "week.ics", kMorning + 3 * kDay, "Stand 07:41", true);  // Friday
  check(bitmap, "briefing_calendar_columns");
}

// Events of several days: once, with their end below the title; in the lines
// of the week on the right.
void test_preview_calendar_several_days() {
  ui::Bitmap bitmap(3 * 214 + 2 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  drawCalendar(bitmap, 0, "several_days.ics", kMorning);
  cal::DisplayConfig place;
  place.location = true;
  drawCalendar(bitmap, 234, "several_days.ics", kMorning, "KW 43", false, place);
  drawCalendar(bitmap, 468, "several_days.ics", kMorning - 4 * kDay, "KW 42");  // the week
  check(bitmap, "briefing_calendar_several_days");
}

// Emoji in titles: icons, and the unknown ones left out.
void test_preview_calendar_emoji() {
  ui::Bitmap bitmap(214, 260);
  bitmap.clear(ui::Color::kWhite);
  drawCalendar(bitmap, 0, "emoji.ics", kMorning);
  check(bitmap, "briefing_calendar_emoji");
}

// All emoji icons in three font sizes (event titles, later events, locations).
void test_preview_emoji_icons() {
  std::string all;
  for (size_t i = 0; i < ui::kEmojiIconCount; i++) {
    const uint32_t cp = ui::kEmojiFirstCodepoint + static_cast<uint32_t>(i);
    all += static_cast<char>(0xE0 | (cp >> 12));
    all += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
    all += static_cast<char>(0x80 | (cp & 0x3F));
  }
  ui::Bitmap bitmap(660, 3 * 40);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas canvas(bitmap, 0, 0, 660, 3 * 40);
  ui::drawText(canvas, ui::fonts::kFraunces20, 10, 28, all);
  ui::drawText(canvas, ui::fonts::kFraunces18, 10, 68, all);
  ui::drawText(canvas, ui::fonts::kRobotoCondensedMedium15, 10, 108, all);
  check(bitmap, "emoji_icons");
}

// An agenda of today with the given timed events (from 08:00, hourly).
std::vector<cal::AgendaDay> todayWith(const std::vector<std::string>& titles) {
  cal::AgendaDay day;
  day.day = cal::localDay(kMorning);
  int hour = 8;
  for (const std::string& title : titles) {
    cal::Entry e;
    e.time = (hour < 10 ? "0" : "") + std::to_string(hour) + ":00";
    hour++;
    e.title = title;
    day.entries.push_back(e);
  }
  return {day};
}

// Settings of the calendar (2026-11-05): the hint "+ 2 weitere Termine",
// places, single lines, events left out; long titles filled up to "…".
void test_preview_calendar_settings() {
  ui::Bitmap bitmap(5 * 214 + 4 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  cal::DisplayConfig more;
  more.more = true;
  more.location = true;
  drawCalendar(bitmap, 0, "busy.ics", kMorning, "KW 43", false, more);  // places first
  drawCalendar(bitmap, 234, "week.ics", kMorning, "KW 43", false, more);
  cal::DisplayConfig plain;
  plain.wrap = false;
  plain.all_day = false;
  plain.past = false;
  plain.exclude = {"KINO"};
  drawCalendar(bitmap, 468, "week.ics", kMorning + 308 * 60, "KW 43", false, plain);
  cal::ColumnOptions options;
  options.note = "KW 43";
  ui::BitmapCanvas long_titles(bitmap, 702, 0, 214, 260);
  cal::drawAgendaColumn(
      long_titles,
      todayWith({"Mittagessen mit Jonas und Mareike", "Elterngespräch mit der Klassenlehrerin",
                 "Abstimmung mit dem Vertrieb zur Messeplanung", "Zahnarzt"}),
      options);
  std::vector<std::string> many;
  for (int i = 0; i < 9; i++) many.push_back("Termin " + std::to_string(i + 1));
  options.display.more = true;
  ui::BitmapCanvas hint(bitmap, 936, 0, 214, 260);
  cal::drawAgendaColumn(hint, todayWith(many), options);
  check(bitmap, "briefing_calendar_settings");
}

// The hint counts only events that are still ahead and needs its line.
void test_calendar_week_line_below_two_wrapped_days() {
  // Photo of 2026-11-16 (step L, end times): today an all-day event and a
  // title in two lines, tomorrow a title in two lines, then two lines of the
  // week. The second one (baseline 254, descender to 259) fits since the
  // dotted rules moved 1 px up; before, it ended at 261 and was left out.
  std::vector<cal::AgendaDay> agenda(5);
  for (size_t i = 0; i < agenda.size(); i++) agenda[i].day = 20543 + static_cast<int64_t>(i);
  cal::Entry all_day;
  all_day.kind = cal::Entry::Kind::kAllDay;
  all_day.title = "HO";
  cal::Entry concert;
  concert.time = "20:00";
  concert.end = "21:00";
  concert.title = "Verena @Tokio Hotel Konzert";
  agenda[0].entries = {all_day, concert};
  cal::Entry pizza;
  pizza.time = "19:00";
  pizza.end = "20:00";
  pizza.title = "Pizza Essen mit FTI Girls&Boys";
  agenda[1].entries = {pizza};
  agenda[2].entries = {all_day};
  cal::Entry friday;
  friday.time = "18:00";
  friday.title = "Gym";
  agenda[4].entries = {friday};
  ui::Bitmap bitmap(367, 260);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas column(bitmap);
  cal::ColumnOptions options;
  options.end_times = true;
  cal::drawAgendaColumn(column, agenda, options);
  // The time of the Friday line, right-aligned, between 240 and 259.
  bool friday_drawn = false;
  for (int y = 240; y < 260; y++) {
    for (int x = 330; x < 367; x++) friday_drawn |= bitmap.get(x, y) == ui::Color::kBlack;
  }
  TEST_ASSERT_TRUE(friday_drawn);
}

void test_calendar_more_hint() {
  std::vector<std::string> titles;
  for (int i = 0; i < 9; i++) titles.push_back("Termin " + std::to_string(i + 1));
  cal::ColumnOptions options;
  options.display.more = true;
  ui::Bitmap with(214, 260), without(214, 260);
  ui::BitmapCanvas a(with), b(without);
  cal::drawAgendaColumn(a, todayWith(titles), options);
  options.display.more = false;
  cal::drawAgendaColumn(b, todayWith(titles), options);
  // Without the hint 8 rows fit (37 + 8 * 27 = 253), with it 7 and the hint
  // ("+ 2 weitere Termine") below.
  const auto blackRows = [](const ui::Bitmap& bm, int y0, int y1) {
    int n = 0;
    for (int y = y0; y < y1; y++) {
      for (int x = 0; x < bm.width(); x++) n += bm.get(x, y) == ui::Color::kBlack;
    }
    return n;
  };
  TEST_ASSERT_GREATER_THAN(0, blackRows(without, 37 + 7 * 27, 37 + 8 * 27));
  TEST_ASSERT_EQUAL_INT(0, blackRows(with, 37 + 7 * 27, 37 + 7 * 27 + 4));
  TEST_ASSERT_GREATER_THAN(0, blackRows(with, 37 + 7 * 27 + 4, 37 + 7 * 27 + 20));
  TEST_ASSERT_EQUAL_STRING("+ 2 weitere Termine",
                           widgets::calendar::moreEvents(ui::Language::kGerman, 2).c_str());
  TEST_ASSERT_EQUAL_STRING("+ 1 more event",
                           widgets::calendar::moreEvents(ui::Language::kEnglish, 1).c_str());
}

std::vector<widgets::mvg::Section> pasing(bool sections) {
  std::ifstream file("test/fixtures/mvg/pasing_20261019.json", std::ios::binary);
  JsonDocument doc;
  widgets::mvg::readDepartures(file, doc);
  JsonDocument config;
  if (sections) {
    deserializeJson(config, R"({"station":"de:09162:10","sections":[
      {"name":"In die Stadt","lines":["S3:H:S","S4:H:S","S5:H:S","S6:H:S","S8:H:S","19:H:T"]},
      {"name":"Raus","lines":["S3:R:S","S4:R:S","S6:R:S","S8:R:S","14:H:T","RB6:H:Z"]}]})");
  } else {
    deserializeJson(config, R"({"station":"de:09162:10"})");
  }
  core::ConfigIssues issues;
  const widgets::mvg::Config c = widgets::mvg::parseConfig(config.as<JsonObjectConst>(), issues);
  return widgets::mvg::departureSections(doc, c, 10);
}

void test_preview_departure_columns() {
  ui::Bitmap bitmap(3 * 280 + 2 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  widgets::mvg::ColumnOptions options;
  options.station = "Pasing";
  options.now_s = kMvgNow;
  ui::BitmapCanvas a(bitmap, 0, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(6, widgets::mvg::drawDeparturesColumn(a, pasing(true), options));
  ui::BitmapCanvas b(bitmap, 300, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(8, widgets::mvg::drawDeparturesColumn(b, pasing(false), options));
  ui::BitmapCanvas c(bitmap, 600, 0, 280, 260);
  options.note = "Stand 22:21";
  options.note_alert = true;
  std::vector<widgets::mvg::Section> empty = pasing(true);
  empty[1].departures.clear();
  widgets::mvg::drawDeparturesColumn(c, empty, options);
  check(bitmap, "briefing_departure_columns");
  TEST_ASSERT_EQUAL_INT(7, widgets::mvg::columnRowsThatFit(260, 2));
  TEST_ASSERT_EQUAL_INT(8, widgets::mvg::columnRowsThatFit(260, 1));
}

// Saved responses of two stations; counts the requests.
class TwoStations : public widgets::mvg::Source {
 public:
  std::vector<std::string> requests;
  bool fetchDepartures(const widgets::mvg::Config& config, JsonDocument& doc) override {
    requests.push_back(config.station + " " + widgets::mvg::transportTypesParam(config));
    const char* file = config.station == "de:09162:8" ? "donnersbergerbruecke_20261019.json"
                                                      : "pasing_20261019.json";
    std::ifstream in(std::string("test/fixtures/mvg/") + file, std::ios::binary);
    return widgets::mvg::readDepartures(in, doc) == DeserializationError::Ok;
  }
};

widgets::mvg::Config mvgConfig(const char* json) {
  JsonDocument doc;
  deserializeJson(doc, json);
  core::ConfigIssues issues;
  const widgets::mvg::Config c = widgets::mvg::parseConfig(doc.as<JsonObjectConst>(), issues);
  TEST_ASSERT_EQUAL_size_t(0, issues.size());
  return c;
}

// "incidents": 0 hides only the disruption text of the view;
// the warning signs at the departures stay.
void test_view_incidents_switch() {
  const char* base = R"("station":"de:09162:10","name":"Pasing","sections":[
        {"name":"In die Stadt","lines":["S3:H:S","S4:H:S","S6:H:S","S8:H:S"]},
        {"name":"Raus","lines":["S3:R:S","S4:R:S","S6:R:S","S8:R:S"]}])";
  auto render = [&](const std::string& extra, bool* has_incidents) {
    TwoStations api;
    widgets::mvg::MvgSource source(mvgConfig(("{" + std::string(base) + extra + "}").c_str()), api);
    TEST_ASSERT_TRUE(source.fetch(kMvgNow));
    *has_incidents = false;
    for (const auto& s : source.sections()) {
      for (const auto& d : s.departures) *has_incidents = *has_incidents || !d.incidents.empty();
    }
    ui::Bitmap bitmap(280, 260);
    bitmap.clear(ui::Color::kWhite);
    ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
    widgets::mvg::DeparturesColumnView view(source);
    widgets::DrawContext context;
    context.now_s = kMvgNow;
    view.draw(canvas, context);
    return std::vector<uint8_t>(bitmap.data(), bitmap.data() + bitmap.size());
  };
  bool on_has = false, off_has = false;
  const auto on = render("", &on_has);
  const auto off = render(R"(,"incidents":0)", &off_has);
  TEST_ASSERT_TRUE(on_has);
  TEST_ASSERT_TRUE(off_has);  // data is still fetched, only drawing is switched off
  TEST_ASSERT_TRUE(on != off);

  // Off looks like a column without any disruption message.
  TwoStations api;
  widgets::mvg::MvgSource source(mvgConfig(("{" + std::string(base) + "}").c_str()), api);
  TEST_ASSERT_TRUE(source.fetch(kMvgNow));
  ui::Bitmap bitmap(280, 260);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
  widgets::mvg::ColumnOptions options;
  options.station = "Pasing";
  options.now_s = kMvgNow;
  widgets::mvg::drawDeparturesColumn(canvas, source.sections(), options);
  TEST_ASSERT_TRUE(off == std::vector<uint8_t>(bitmap.data(), bitmap.data() + bitmap.size()));
  TEST_ASSERT_EQUAL_INT(0, options.incident_lines);  // the default draws no text
}

// Only the first message is shown; the others as "+2". The lines
// stand in front only if the column shows more than one line.
void test_incident_label() {
  const std::vector<widgets::mvg::Incident> three = {
      {"Reparatur an einem Signal", {"S2"}},
      {"Verspätung eines vorausfahrenden Zuges", {"S2", "S3"}},
      {"Technische Störung am Zug", {"S3"}}};
  auto label = widgets::mvg::incidentLabel(three, true, 400, ui::Language::kGerman);
  TEST_ASSERT_EQUAL_STRING("S2: Reparatur an einem Signal", label.text.c_str());
  TEST_ASSERT_EQUAL_STRING("+2", label.more.c_str());
  label = widgets::mvg::incidentLabel(three, false, 400, ui::Language::kEnglish);
  TEST_ASSERT_EQUAL_STRING("Reparatur an einem Signal", label.text.c_str());
  TEST_ASSERT_EQUAL_STRING("+2", label.more.c_str());
  label = widgets::mvg::incidentLabel({three[1]}, true, 400, ui::Language::kGerman);
  TEST_ASSERT_EQUAL_STRING("S2, S3: Verspätung eines vorausfahrenden Zuges", label.text.c_str());
  TEST_ASSERT_EQUAL_STRING("", label.more.c_str());
  label = widgets::mvg::incidentLabel({three[0], three[2]}, true, 400, ui::Language::kGerman);
  TEST_ASSERT_EQUAL_STRING("+1", label.more.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "", widgets::mvg::incidentLabel({}, true, 400, ui::Language::kGerman).text.c_str());
}

// Only as many lines as fit in a third of the width stand in front of the
// message; the first always.
void test_notice_prefix() {
  const std::vector<std::string> many = {"S1", "S2", "S3", "S4", "S6", "S7", "S8", "S20"};
  TEST_ASSERT_EQUAL_STRING("", ui::noticePrefix({}, 300).c_str());
  TEST_ASSERT_EQUAL_STRING("S1, S2: ", ui::noticePrefix({"S1", "S2"}, 300).c_str());
  TEST_ASSERT_EQUAL_STRING("S1, S2, S3 \u2026: ", ui::noticePrefix(many, 300).c_str());
  TEST_ASSERT_EQUAL_STRING("ICE 1234 \u2026: ",
                           ui::noticePrefix({"ICE 1234", "ICE 5678"}, 60).c_str());
  const auto label =
      widgets::mvg::incidentLabel({{"Stellwerksstörung", many}}, true, 300, ui::Language::kGerman);
  TEST_ASSERT_EQUAL_STRING("S1, S2, S3 \u2026: Stellwerksstörung", label.text.c_str());
}

void test_preview_departure_incidents() {
  ui::Bitmap bitmap(3 * 280 + 2 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  widgets::mvg::ColumnOptions options;
  options.station = "Pasing";
  options.now_s = kMvgNow;
  options.incident_lines = 2;

  // Two directions with the disruption messages of the departures drawn.
  TwoStations api;
  widgets::mvg::MvgSource directions(mvgConfig(R"({"station":"de:09162:10","sections":[
        {"name":"In die Stadt","lines":["S3:H:S","S4:H:S","S6:H:S","S8:H:S"]},
        {"name":"Raus","lines":["S3:R:S","S4:R:S","S6:R:S","S8:R:S"]}]})"),
                                     api);
  TEST_ASSERT_TRUE(directions.fetch(kMvgNow));
  TEST_ASSERT_EQUAL_size_t(1, api.requests.size());
  std::vector<std::string> text;
  ui::BitmapCanvas a(bitmap, 0, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(
      4, widgets::mvg::drawDeparturesColumn(a, directions.sections(), options, &text));
  TEST_ASSERT_EQUAL_size_t(2, text.size());

  // Two stations: one request each, the sections in the configured order.
  api.requests.clear();
  widgets::mvg::MvgSource stations(mvgConfig(R"({"station":"de:09162:10","sections":[
        {"name":"Pasing","lines":["S3:H:S","S4:H:S"]},
        {"name":"Donnersbergerbr.","station":"de:09162:8"}]})"),
                                   api);
  TEST_ASSERT_TRUE(stations.fetch(kMvgNow));
  TEST_ASSERT_EQUAL_size_t(2, api.requests.size());
  TEST_ASSERT_EQUAL_STRING("de:09162:10 SBAHN", api.requests[0].c_str());
  TEST_ASSERT_EQUAL_STRING("de:09162:8 SBAHN,UBAHN,TRAM,BUS,REGIONAL_BUS,BAHN",
                           api.requests[1].c_str());
  TEST_ASSERT_EQUAL_STRING("Pasing", stations.sections()[0].name.c_str());
  TEST_ASSERT_TRUE(stations.sections()[0].own_station);
  TEST_ASSERT_TRUE(stations.sections()[1].own_station);
  TEST_ASSERT_FALSE(directions.sections()[0].own_station);
  options.incident_lines = 0;
  ui::BitmapCanvas b(bitmap, 300, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(7, widgets::mvg::drawDeparturesColumn(b, stations.sections(), options));

  // One list with the messages of its departures, in English; the age badge
  // stays on the title.
  options.incident_lines = 2;
  options.language = ui::Language::kEnglish;
  options.note = "Stand 22:21";
  options.note_alert = true;
  ui::BitmapCanvas c(bitmap, 600, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(6, widgets::mvg::drawDeparturesColumn(c, pasing(false), options, &text));
  TEST_ASSERT_EQUAL_size_t(2, text.size());
  check(bitmap, "briefing_departure_incidents");

  // A failed request keeps the old data.
  class Failing : public widgets::mvg::Source {
   public:
    bool fetchDepartures(const widgets::mvg::Config&, JsonDocument&) override { return false; }
  } failing;
  widgets::mvg::MvgSource none(mvgConfig(R"({"station":"de:09162:10"})"), failing);
  TEST_ASSERT_FALSE(none.fetch(kMvgNow));
  TEST_ASSERT_TRUE(none.sections().empty());
}

// Hand-written response (test/fixtures/mvg/rules_incidents.json, times from
// 2026-10-19 05:00 UTC like the other rules_*.json), one minute before the
// first departure.
constexpr int64_t kIncidentsNow = 1792386000 - 60;

class IncidentsFixture : public widgets::mvg::Source {
 public:
  bool fetchDepartures(const widgets::mvg::Config&, JsonDocument& doc) override {
    std::ifstream in("test/fixtures/mvg/rules_incidents.json", std::ios::binary);
    return widgets::mvg::readDepartures(in, doc) == DeserializationError::Ok;
  }
};

// The disruption text is made from the departures that are drawn, not from
// everything the API sent (2026-10-28: three messages above two trains).
void test_incidents_only_of_drawn_departures() {
  IncidentsFixture api;
  widgets::mvg::MvgSource source(mvgConfig(R"({"station":"de:09162:10","sections":[
        {"name":"Zentrum","lines":["S2:H:S"]},{"name":"Auswaerts","lines":["S2:R:S"]}]})"),
                                 api);
  TEST_ASSERT_TRUE(source.fetch(kIncidentsNow));
  // The response has three different texts for S2, in all departures ...
  std::vector<widgets::mvg::Incident> all;
  for (const auto& s : source.sections()) {
    for (const auto& d : s.departures) {
      for (const auto& m : d.incidents) widgets::mvg::mergeIncidents(all, {{m.message, {m.line}}});
    }
  }
  TEST_ASSERT_EQUAL_size_t(3, all.size());

  // ... but with three and two rows only two of them are on the display: the
  // first one and "+1".
  widgets::mvg::ColumnOptions options;
  options.station = "Test";
  options.now_s = kIncidentsNow;
  options.incident_lines = 2;
  ui::Bitmap bitmap(280, 260);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
  std::vector<std::string> text;
  const int drawn = widgets::mvg::drawDeparturesColumn(canvas, source.sections(), options, &text);
  TEST_ASSERT_EQUAL_INT(5, drawn);
  TEST_ASSERT_EQUAL_size_t(1, text.size());
  TEST_ASSERT_EQUAL_STRING("defektes Stellwerk +1", text[0].c_str());  // no "S2: "

  // Fewer rows (a lower column): only the first message, nothing else.
  ui::Bitmap low(280, 214);
  low.clear(ui::Color::kWhite);
  ui::BitmapCanvas low_canvas(low, 0, 0, 280, 214);
  widgets::mvg::drawDeparturesColumn(low_canvas, source.sections(), options, &text);
  TEST_ASSERT_EQUAL_size_t(1, text.size());
  TEST_ASSERT_EQUAL_STRING("defektes Stellwerk", text[0].c_str());

  // More rows (a taller column): the further messages are counted.
  ui::Bitmap tall(280, 400);
  tall.clear(ui::Color::kWhite);
  ui::BitmapCanvas tall_canvas(tall, 0, 0, 280, 400);
  widgets::mvg::drawDeparturesColumn(tall_canvas, source.sections(), options, &text);
  TEST_ASSERT_EQUAL_size_t(1, text.size());
  TEST_ASSERT_EQUAL_STRING("defektes Stellwerk +2", text[0].c_str());
}

// A long message above two sections gets two lines of text and every
// section keeps two departures (2026-10-28: the text must not be cut to one
// line while the display has the room).
void test_incident_text_two_lines_with_two_departures_each() {
  const std::string message =
      "Wegen einer Stellwerksstörung kommt es zu Verspätungen und Ausfällen auf der gesamten "
      "Strecke zwischen Petershausen und München Hbf";
  auto sections = [&](bool own_stations) {
    std::vector<widgets::mvg::Section> result(2);
    result[0].name = "Zentrum";
    result[1].name = "Auswärts";
    for (auto& s : result) {
      s.own_station = own_stations;
      for (int i = 0; i < 6; i++) {
        widgets::mvg::Departure d;
        d.line = "S2";
        d.destination = "Dachau";
        d.planned = kIncidentsNow + 600 * i;
        d.incidents = {{message, "S2"}};
        s.departures.push_back(d);
      }
    }
    return result;
  };
  widgets::mvg::ColumnOptions options;
  options.station = "Test";
  options.now_s = kIncidentsNow;
  options.incident_lines = 2;
  for (const bool own_stations : {false, true}) {
    ui::Bitmap bitmap(280, 260);
    bitmap.clear(ui::Color::kWhite);
    ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
    std::vector<std::string> text;
    const int drawn =
        widgets::mvg::drawDeparturesColumn(canvas, sections(own_stations), options, &text);
    TEST_ASSERT_EQUAL_size_t(2, text.size());
    TEST_ASSERT_TRUE(drawn >= 4);
  }
  // One list: two lines of text as well (up to 0.4 three), and still more
  // than two rows.
  std::vector<widgets::mvg::Section> list(1);
  list[0] = sections(false)[0];
  list[0].name.clear();
  ui::Bitmap bitmap(280, 260);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
  std::vector<std::string> text;
  int drawn = widgets::mvg::drawDeparturesColumn(canvas, list, options, &text);
  TEST_ASSERT_EQUAL_size_t(2, text.size());
  TEST_ASSERT_TRUE(drawn >= 4);

  // "incidents": 1 (the default) cuts the text to one line ending with "…";
  // two directions get 3 + 2 departures, two stations 3 + 3.
  options.incident_lines = 1;
  for (const bool own_stations : {false, true}) {
    bitmap.clear(ui::Color::kWhite);
    drawn = widgets::mvg::drawDeparturesColumn(canvas, sections(own_stations), options, &text);
    TEST_ASSERT_EQUAL_size_t(1, text.size());
    TEST_ASSERT_TRUE(text[0].find("\u2026") != std::string::npos);
    TEST_ASSERT_EQUAL_INT(own_stations ? 6 : 5, drawn);
  }
}

// Departures of the made-up cases below: `incident` on the departures with
// a "!" in the pattern, "x" = cancelled.
widgets::mvg::Section incidentSection(const char* name, bool own_station, const char* line,
                                      const char* destination, const char* pattern,
                                      const std::string& incident) {
  widgets::mvg::Section s;
  s.name = name;
  s.own_station = own_station;
  int minute = 0;
  for (const char* p = pattern; *p != '\0'; p++, minute += 10) {
    widgets::mvg::Departure d;
    d.line = line;
    d.destination = destination;
    d.planned = kIncidentsNow + 60 + minute * 60;
    d.transport = widgets::mvg::TransportType::kSBahn;
    d.cancelled = *p == 'x';
    d.warning = *p == 'x' || *p == '!';
    if (d.warning) d.incidents = {{incident, line}};
    s.departures.push_back(d);
  }
  return s;
}

// A cut disruption text ends with "…" after the last letter that fits, as a
// single line, as the last of two lines and before "+1" (2026-11-23).
void test_incident_text_is_cut_at_the_letter() {
  const std::string message =
      "Wegen eines Polizeieinsatzes kommt es zu Verzögerungen im Betriebsablauf";
  widgets::mvg::ColumnOptions options;
  options.station = "Test";
  options.now_s = kIncidentsNow;
  auto draw = [&](widgets::mvg::Section list, int lines) {
    list.name.clear();
    ui::Bitmap bitmap(280, 260);
    bitmap.clear(ui::Color::kWhite);
    ui::BitmapCanvas canvas(bitmap, 0, 0, 280, 260);
    options.incident_lines = lines;
    std::vector<std::string> text;
    widgets::mvg::drawDeparturesColumn(canvas, {list}, options, &text);
    for (const std::string& line : text) {
      TEST_ASSERT_TRUE(ui::textWidth(ui::fonts::kRobotoCondensedMedium17, line) <= 280 - 24);
    }
    return text;
  };
  widgets::mvg::Section list = incidentSection("", false, "S2", "Dachau", "!...", message);

  std::vector<std::string> text = draw(list, 1);
  TEST_ASSERT_EQUAL_size_t(1, text.size());
  TEST_ASSERT_EQUAL_STRING("Wegen eines Polizeieinsatzes kom\u2026", text[0].c_str());
  text = draw(list, 2);
  TEST_ASSERT_EQUAL_size_t(2, text.size());
  TEST_ASSERT_EQUAL_STRING("Wegen eines Polizeieinsatzes kommt", text[0].c_str());
  TEST_ASSERT_EQUAL_STRING("es zu Verzögerungen im Betriebsabl\u2026", text[1].c_str());

  // A second message: "+1" stays at the end, the text before it is cut.
  list.departures[1].warning = true;
  list.departures[1].incidents = {{"Bauarbeiten", "S2"}};
  text = draw(list, 1);
  TEST_ASSERT_EQUAL_size_t(1, text.size());
  TEST_ASSERT_EQUAL_STRING("Wegen eines Polizeieinsatzes ko\u2026 +1", text[0].c_str());
  text = draw(list, 2);
  TEST_ASSERT_EQUAL_size_t(2, text.size());
  TEST_ASSERT_EQUAL_STRING("Wegen eines Polizeieinsatzes kommt", text[0].c_str());
  TEST_ASSERT_EQUAL_STRING("es zu Verzögerungen im Betriebs\u2026 +1", text[1].c_str());
}

// Long messages: pin line on top and the text below it (two directions and
// two stations), hyphenation, "+1", the cancellation sign before the
// time (2026-10-28).
void test_incident_variants() {
  const std::string long_message =
      "Wegen einer Stellwerksstörung kommt es zu Verspätungen und Ausfällen";
  ui::Bitmap bitmap(3 * 280 + 2 * 20, 260);
  bitmap.clear(ui::Color::kWhite);
  widgets::mvg::ColumnOptions options;
  options.station = "Karlsfeld";
  options.now_s = kIncidentsNow;
  options.incident_lines = 2;
  std::vector<std::string> text;

  // Two directions of one line: no prefix; a second message: "+1".
  std::vector<widgets::mvg::Section> directions = {
      incidentSection("München", false, "S2", "Markt Schwaben", "x!..", long_message),
      incidentSection("Dachau", false, "S2", "Petershausen", "x!..", long_message)};
  directions[1].departures[1].incidents = {{"Bauarbeiten", "S2"}};
  ui::BitmapCanvas a(bitmap, 0, 0, 280, 260);
  TEST_ASSERT_EQUAL_INT(4, widgets::mvg::drawDeparturesColumn(a, directions, options, &text));
  TEST_ASSERT_EQUAL_size_t(2, text.size());
  TEST_ASSERT_TRUE(text[0].rfind("S2:", 0) == std::string::npos);
  TEST_ASSERT_TRUE(text[1].size() > 10 && text[1].find(" +1") == text[1].size() - 3);

  // Two stations: the text stands below the pin title of the first one.
  std::vector<widgets::mvg::Section> stations = {
      incidentSection("Karlsfeld", true, "S2", "Dachau", "x!..", long_message),
      incidentSection("Dachau Bf", true, "S2", "München", "!...", long_message)};
  ui::BitmapCanvas b(bitmap, 300, 0, 280, 260);
  TEST_ASSERT_TRUE(widgets::mvg::drawDeparturesColumn(b, stations, options, &text) >= 4);
  TEST_ASSERT_EQUAL_size_t(2, text.size());

  // One list with two lines: the line in front of the message.
  widgets::mvg::Section list = incidentSection("", false, "S2", "Dachau", "!x..", long_message);
  list.departures[2].line = "S3";
  list.departures[3].line = "S3";
  ui::BitmapCanvas c(bitmap, 600, 0, 280, 260);
  widgets::mvg::drawDeparturesColumn(c, {list}, options, &text);
  TEST_ASSERT_TRUE(text[0].rfind("S2: ", 0) == 0);
  check(bitmap, "briefing_departure_incidents_long");
}

// --- System page ------------------------------------------------------------------------

namespace {

constexpr int64_t kSystemNow = 1793947330;  // 2026-11-06 07:42:10 CET

// A morning with a short Wi-Fi dropout and a calendar address that stopped
// working, after a planned restart the evening before.
std::vector<core::LogEntry> systemLogSample() {
  std::vector<core::LogEntry> entries;
  uint32_t seq = 0;
  auto add = [&](uint16_t boot, int64_t wall, uint32_t up, core::LogLevel level, const char* area,
                 const char* text) {
    core::LogEntry e;
    e.wall_s = wall;
    e.uptime_s = up;
    e.boot = boot;
    e.seq = ++seq;
    e.level = level;
    std::snprintf(e.area, sizeof(e.area), "%s", area);
    std::snprintf(e.text, sizeof(e.text), "%s", text);
    entries.push_back(e);
  };
  using L = core::LogLevel;
  const int64_t t = kSystemNow;
  add(2, t - 50000, 30000, L::kInfo, "system", "restarting (settings saved)");
  add(3, 0, 0, L::kInfo, "system", "start 0.3.0-dev, reason: software restart");
  add(3, 0, 4, L::kInfo, "wifi", core::wifiConnectedText(4, -61, 6).c_str());
  add(3, t - 49990, 5, L::kInfo, "time", "clock set (NTP)");
  add(3, t - 3600, 2600, L::kInfo, "mvg", core::fetchSummaryText(60, 0, 800, 1400).c_str());
  add(3, t - 3600, 2600, L::kInfo, "memory",
      core::memoryText(183 * 1024, 141 * 1024, 96 * 1024, 7602 * 1024).c_str());
  add(3, t - 1490, 48500, L::kWarning, "wifi", "disconnected, reason 200 (BEACON_TIMEOUT)");
  add(3, t - 1481, 48509, L::kInfo, "wifi", core::wifiConnectedText(9, -64, 6).c_str());
  add(3, t - 1430, 48560, L::kWarning, "calendar", "fetch failed: HTTP 404 (1.2 s)");
  add(3, t - 1200, 48790, L::kInfo, "keys", "KEY1: refresh");
  add(3, t - 1190, 48800, L::kInfo, "calendar", "works again after 1 failed attempt (0:04:00)");
  add(3, t - 730, 49260, L::kWarning, "calendar", "fetch failed: HTTP 404 (1.1 s)");
  add(3, t - 600, 49390, L::kInfo, "mvg", core::fetchSummaryText(59, 1, 900, 3100).c_str());
  add(3, t - 600, 49390, L::kInfo, "weather", core::fetchSummaryText(2, 0, 1600, 1700).c_str());
  add(3, t - 600, 49390, L::kInfo, "calendar", core::fetchSummaryText(2, 2, 2800, 3000).c_str());
  add(3, t - 600, 49390, L::kInfo, "memory",
      core::memoryText(179 * 1024, 138 * 1024, 92 * 1024, 7598 * 1024).c_str());
  add(3, t - 600, 49390, L::kInfo, "wifi", core::wifiSignalText(-78).c_str());
  add(3, t - 140, 49850, L::kError, "calendar", "failing for 30 min (3 attempts): HTTP 404");
  add(3, t - 5, 49985, L::kInfo, "keys", "KEY2: system page (waited 2.4 s)");
  std::reverse(entries.begin(), entries.end());  // newest first
  return entries;
}

core::SystemReport systemReportSample() {
  core::SystemReport r;
  core::DeviceInfo& d = r.device;
  d.firmware = "0.3.0-dev";
  d.uptime_s = 49990;
  d.restart_reason = "software restart";
  d.boot = 3;
  d.wifi_connected = true;
  d.rssi_dbm = -78;  // weak: no warning sign while connected
  d.heap_free = 179 * 1024;
  d.heap_min_free = 138 * 1024;
  d.heap_largest = 92 * 1024;
  d.psram_free = 7598 * 1024;
  d.psram_size = 8 * 1024 * 1024;
  d.time_valid = true;
  core::SourceReport mvg;
  mvg.name = "mvg";
  mvg.state = core::DataState::kFresh;
  mvg.last_success_wall_s = kSystemNow - 9;
  mvg.last_duration_ms = 850;
  mvg.last_bytes = 21 * 1024;
  mvg.next_fetch_wall_s = kSystemNow + 51;
  mvg.successes = 830;
  mvg.failures = 3;
  mvg.fails = 2;
  mvg.fails_24h = 1;
  mvg.last_failure_wall_s = kSystemNow - 2400;
  mvg.problem = "timed out after 0 bytes";
  core::SourceReport weather;
  weather.name = "weather";
  weather.state = core::DataState::kFresh;
  weather.last_success_wall_s = kSystemNow - 700;
  weather.last_duration_ms = 1620;
  weather.last_bytes = 6 * 1024;
  weather.next_fetch_wall_s = kSystemNow + 1100;
  weather.successes = 28;
  core::SourceReport calendar;
  calendar.name = "calendar";
  calendar.state = core::DataState::kStale;
  calendar.last_success_wall_s = kSystemNow - 1190;
  calendar.last_duration_ms = 1100;
  calendar.last_bytes = 143 * 1024;
  calendar.next_fetch_wall_s = kSystemNow + 50;
  calendar.successes = 54;
  calendar.failures = 4;
  calendar.fails = 1;
  calendar.fails_24h = 1;
  calendar.failures_in_row = 3;
  calendar.last_failure_wall_s = kSystemNow - 130;
  calendar.problem = "HTTP 404";
  // The fourth: a widget of its own besides the departures and the calendar,
  // with the weather only in the band; the longest name.
  core::SourceReport db = mvg;
  db.name = "db";
  db.last_duration_ms = 2340;
  db.last_bytes = 58 * 1024;
  db.fails = db.fails_24h = 0;
  r.sources = {mvg, weather, calendar, db};
  r.wifi_drops = 1;
  r.wifi_drops_24h = 1;
  r.warnings = 3;
  r.errors = 1;
  return r;
}

}  // namespace

// The system page (KEY2, always English) with a morning of a Wi-Fi dropout,
// a weak signal and a failing calendar address, and right after a crash
// without a clock.
void test_preview_system_page() {
  const std::vector<core::LogEntry> log = systemLogSample();
  const core::SystemReport report = systemReportSample();
  ui::Bitmap bitmap(800, 2 * 480 + 10);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas gap(bitmap, 0, 480, 800, 10);
  gap.fillDotted(0, 0, 800, 10);
  ui::BitmapCanvas morning(bitmap, 0, 0, 800, 480);
  const size_t lines = widgets::briefing::systemPageLogLines();
  TEST_ASSERT_EQUAL(23, lines);
  widgets::briefing::drawSystemPage(
      morning, report,
      std::vector<core::LogEntry>(log.begin(), log.begin() + std::min(log.size(), lines)),
      kSystemNow);

  // After a crash: the lines before it came back from the RTC memory, the
  // clock is not set yet, no data yet.
  core::SystemReport crash = report;
  crash.device.uptime_s = 12;
  crash.device.restart_reason = "crash (panic)";
  crash.device.restart_unplanned = true;
  crash.device.wifi_connected = false;
  crash.device.time_valid = false;
  crash.device.heap_min_free = crash.device.heap_free;
  // The fails of the last 24 hours came back from the RTC memory too.
  for (core::SourceReport& s : crash.sources) {
    const uint32_t day = s.fails_24h;
    s = {s.name};
    s.fails_24h = day;
  }
  crash.wifi_drops = 0;
  crash.warnings = 1;
  crash.errors = 1;
  std::vector<core::LogEntry> after;
  core::LogEntry e;
  e.boot = 4;
  e.level = core::LogLevel::kError;
  e.uptime_s = 0;
  std::snprintf(e.area, sizeof(e.area), "system");
  std::snprintf(e.text, sizeof(e.text), "start 0.3.0-dev, reason: crash (panic)");
  after.push_back(e);
  for (const core::LogEntry& old : log) {
    if (old.level != core::LogLevel::kInfo || std::string(old.area) == "system") {
      after.push_back(old);
    }
  }
  ui::BitmapCanvas crashed(bitmap, 0, 490, 800, 480);
  widgets::briefing::drawSystemPage(crashed, crash, after, 0);
  check(bitmap, "system_page");
}

// A rejected or lost connection names the signal of that access point
// (a near access point refuses the device, a far one is taken).
void test_wifi_failed_text() {
  TEST_ASSERT_EQUAL_STRING("attempt failed, -41 dBm, reason 202 (AUTH_FAIL)",
                           core::wifiFailedText(false, -41, 202, "AUTH_FAIL").c_str());
  TEST_ASSERT_EQUAL_STRING("disconnected, -78 dBm, reason 200 (BEACON_TIMEOUT)",
                           core::wifiFailedText(true, -78, 200, "BEACON_TIMEOUT").c_str());
  // No signal (0 or the driver's minimum): left out.
  TEST_ASSERT_EQUAL_STRING("attempt failed, reason 201 (NO_AP_FOUND)",
                           core::wifiFailedText(false, 0, 201, "NO_AP_FOUND").c_str());
  TEST_ASSERT_EQUAL_STRING("disconnected, reason 201 (NO_AP_FOUND)",
                           core::wifiFailedText(true, -127, 201, "NO_AP_FOUND").c_str());
  TEST_ASSERT_EQUAL_STRING("disconnected, no reason reported (status 0)",
                           core::wifiSilentLossText(0).c_str());
}

// The longest form of every log text with numbers fits a line of the log on
// the system page, and the Wi-Fi rows fit the overview (Befund 2026-11-06:
// "verbunden · -78 dBm (schwach)" with a warning sign was cut off).
void test_system_page_longest_texts_fit() {
  const int log_width = widgets::briefing::systemPageLogTextWidth();
  const int value_width = widgets::briefing::systemPageValueWidth();
  TEST_ASSERT_GREATER_THAN(250, log_width);
  const ui::Font& log_font = ui::fonts::kRobotoCondensedMedium15;
  const ui::Font& value_font = ui::fonts::kRobotoCondensedBold16;
  const std::vector<std::string> log_lines = {
      core::startText("0.10.0-rc.1", "USB (flashing or reset)"),
      core::startText("0.10.0-rc.1", "voltage drop (brownout)"),
      core::wifiConnectedText(86400 + 86399, -100, 13),
      core::wifiSignalText(-100),
      core::wifiSignalText(-30),
      core::wifiRestartText(99),
      core::wifiSilentLossText(255),
      // The usual rejection with a signal.
      core::wifiFailedText(false, -100, 202, "AUTH_FAIL"),
      // Longer names are cut at the end; signal and reason stay.
      core::wifiFailedText(true, -100, 200, ""),
      // Internal heap and PSRAM of the ESP32-S3 (512 KB, 8 MB) at most.
      core::memoryText(512 * 1024, 512 * 1024, 512 * 1024, 8192 * 1024),
      // At most one success a minute and one failure every 10 s.
      core::fetchSummaryText(360, 360, 99900, 99900),
      "fetch stopped for a button after " + core::secondsText(99900),
      "slow fetch: " + core::secondsText(99900),
      // Hourly lines: longest phases, refreshes of the panel.
      core::fetchPhasesText(99900, 99900, 99900, 99900),
      core::refreshSummaryText(999, 99900, 99, 99900),
      "KEY2: system page (waited 99.9 s)",
  };
  for (const std::string& line : log_lines) {
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(log_width, ui::textWidth(log_font, line), line.c_str());
  }
  const std::vector<std::string> values = {"connected", "not connected", "-100 dBm (excellent)",
                                           "-100 dBm (weak)", "voltage drop (brownout)"};
  for (const std::string& value : values) {
    // Without a warning sign; "not connected" has one (about 20 px).
    const int extra = value == "not connected" ? 20 : 0;
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(value_width, ui::textWidth(value_font, value) + extra,
                                      value.c_str());
  }
  // The fail and drop counters fit (a fail a minute for a day: 1440).
  for (const char* label : {"Fails", "Drops"}) {
    const std::string line = core::faultCountText(label, 99999, 9999);
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(
        value_width, ui::textWidth(ui::fonts::kRobotoCondensedMedium15, line), line.c_str());
  }
  // Both lines of a source fit: the longest names with a state and the
  // fail counters, and the last answer of today with the next fetch.
  const int source_width = widgets::briefing::systemPageSourceLineWidth();
  for (const char* line :
       {"MVG departures  not set up  99 · 99", "DB departures  not set up  99 · 99"}) {
    TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(source_width + 12, ui::textWidth(value_font, line), line);
  }
  const std::string answer = "ok 07:42 · 19.9 s · 256 KB · next 07:43";
  TEST_ASSERT_LESS_OR_EQUAL_MESSAGE(
      source_width, ui::textWidth(ui::fonts::kRobotoCondensedMedium15, answer), answer.c_str());
  // As many sources as can be active at once end above
  // "KEY2: back": one per column, and those the band shows without one.
  size_t sources = ui::kMaxColumns;
  for (const widgets::WidgetType& type : widgets::widgetTypes()) sources += type.band_alone;
  const int key2_top = 480 - ui::kMarginBottom - ui::fonts::kRobotoCondensedMedium16.cap_height;
  TEST_ASSERT_LESS_OR_EQUAL(key2_top - 8, widgets::briefing::systemPageSourcesBottom(sources) + 4);
}

// --- Band ---------------------------------------------------------------------------

// Start screen: loading the data (German), and waiting for a saved Wi-Fi
// with a long name (English).
void test_preview_start_screen() {
  ui::Bitmap bitmap(800, 2 * 480 + 10);
  bitmap.clear(ui::Color::kWhite);
  ui::BitmapCanvas gap(bitmap, 0, 480, 800, 10);
  gap.fillDotted(0, 0, 800, 10);
  ui::BitmapCanvas loading(bitmap, 0, 0, 800, 480);
  widgets::briefing::drawStartScreen(loading, ui::Language::kGerman, {"0.1.0", "Heimnetz"}, false);
  ui::BitmapCanvas waiting(bitmap, 0, 490, 800, 480);
  widgets::briefing::drawStartScreen(
      waiting, ui::Language::kEnglish,
      {"0.1.0",
       "A very long network name that goes on and on and on and on and on and on "
       "and on and on and on and on and on and on and on and on"},
      true);
  check(bitmap, "start_screen");
}

// The version does not move when the status above it changes.
void test_start_screen_version_stays() {
  ui::Bitmap waiting(800, 480);
  ui::BitmapCanvas waiting_canvas(waiting, 0, 0, 800, 480);
  widgets::briefing::drawStartScreen(waiting_canvas, ui::Language::kGerman, {"0.1.0", "Heimnetz"},
                                     true);
  ui::Bitmap loading(800, 480);
  ui::BitmapCanvas loading_canvas(loading, 0, 0, 800, 480);
  widgets::briefing::drawStartScreen(loading_canvas, ui::Language::kGerman, {"0.1.0", "Heimnetz"},
                                     false);
  const int top = 480 - ui::kMarginBottom - ui::fonts::kRobotoCondensedMedium16.cap_height;
  int black = 0;
  for (int y = top; y < 480; ++y) {
    for (int x = 0; x < 800; ++x) {
      TEST_ASSERT_TRUE(waiting.get(x, y) == loading.get(x, y));
      black += waiting.get(x, y) == ui::Color::kBlack;
    }
  }
  TEST_ASSERT_GREATER_THAN(0, black);
}

void test_preview_bands() {
  ui::Bitmap bitmap(800, 3 * 205 + 2 * 10);
  bitmap.clear(ui::Color::kWhite);
  struct Case {
    wx::Forecast forecast;
    int64_t now;
    bool online;
    ui::Language language;
  };
  std::vector<int> rain = rainFrom(14, 40);
  for (int h = 16; h < 24; h++) rain[h] = 85;
  const Case cases[] = {
      // Morning, rain from 16 h.
      {forecast(course(7, 14), rain, Condition::kRain, Condition::kRain), kMorning, true,
       ui::Language::kGerman},
      // Noon, offline, rain possible.
      {forecast(course(9, 16), rainFrom(15, 45), Condition::kRain, Condition::kPartlyCloudy),
       kMidnight + 12 * 3600, false, ui::Language::kGerman},
      // Clear evening in English.
      {forecast(course(4, 11), {0}, Condition::kOvercast, Condition::kClear, kMidnight, false),
       kMidnight + 20 * 3600 + 15 * 60, true, ui::Language::kEnglish},
  };
  for (int i = 0; i < 3; i++) {
    widgets::DrawContext context;
    context.now_s = cases[i].now;
    context.language = cases[i].language;
    context.network_connected = cases[i].online;
    ui::BitmapCanvas canvas(bitmap, 0, i * 215, 800, 205);
    Band data;
    data.forecast = &cases[i].forecast;
    data.as_of = "11:48";
    drawBand(canvas, context, data);
  }
  check(bitmap, "briefing_bands");

  widgets::DrawContext context;
  context.now_s = kMorning;
  context.network_connected = true;
  Band data;
  data.forecast = &cases[0].forecast;
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Erst trocken, ab 16\u00a0Uhr Regen \u2013 Schirm mit. Bis\u00a014°.",
      bandSentence(context, data).c_str());
  // Without weather data only the greeting, the longer one (2026-11-24);
  // offline with the time.
  TEST_ASSERT_EQUAL_STRING("Guten Morgen und einen schönen Dienstag.",
                           bandSentence(context, Band{}).c_str());
  context.network_connected = false;
  Band offline;
  offline.as_of = "07:12";
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Keine Verbindung zum WLAN \u2013 die Angaben sind von 07:12.",
      bandSentence(context, offline).c_str());
  context.now_s = 0;  // no time yet
  TEST_ASSERT_EQUAL_STRING("", bandSentence(context, Band{}).c_str());
}

void test_sentence_parts() {
  std::vector<int> rain = rainFrom(16, 80);
  const wx::Forecast wet = forecast(course(7, 14), rain, Condition::kRain, Condition::kRain);
  std::vector<widgets::mvg::Section> sections(2);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true),
                            departure("S2", "Dachau", kMorning + 2 * 3600, true)};
  sections[1].departures = {departure("S2", "Erding", kMorning + 7 * 60, false)};

  widgets::DrawContext context;
  context.now_s = kMorning;
  Band in;
  in.forecast = &wet;
  in.departures = &sections;
  in.as_of = "07:12";
  // Offline, the weather and the cancellation, in this order.
  std::vector<widgets::Part> parts = sentenceParts(context, in);
  TEST_ASSERT_EQUAL_size_t(3, parts.size());
  TEST_ASSERT_EQUAL_STRING("Keine Verbindung zum WLAN – die Angaben sind von 07:12.",
                           parts[0].text.c_str());
  TEST_ASSERT_EQUAL_INT(10, parts[1].rank);
  TEST_ASSERT_EQUAL_INT(20, parts[2].rank);
  TEST_ASSERT_EQUAL_STRING("Die S2 um\u00a007:54 nach Dachau fällt aus.", parts[2].text.c_str());
  // In this order the three do not fit even in their shorter forms
  // and without the greeting; the cancellation (below the weather) gives
  // way and the greeting comes back.
  std::string used;
  const br::SentenceLayout layout = br::layoutParts("Guten Morgen.", parts, &used);
  TEST_ASSERT_TRUE(layout.lines.size() <= 3);
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Kein WLAN – Stand 07:12. Erst trocken, ab 16\u00a0Uhr Regen – Schirm mit.",
      used.c_str());
  // Two parts: both shorter (longer ones go beyond 85 %); the greeting stays.
  context.network_connected = true;
  br::layoutParts("Guten Morgen.", sentenceParts(context, in), &used);
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Erst trocken, ab 16\u00a0Uhr Regen – Schirm mit. S2 um\u00a007:54 fällt aus.",
      used.c_str());
  // A part that does not fit even in its shorter form is left out.
  const std::vector<widgets::Part> skip = {
      {0, "Kein WLAN seit 07:12.", ""},
      {10, "Die S2 um\u00a007:54 nach Dachau fällt aus.", ""},
      {30,
       "Heute regnet es den ganzen Tag und am Abend kommt noch ein Gewitter dazu, das bis in die "
       "Nacht anhält und Hagel bringen kann.",
       "Heute regnet es den ganzen Tag und abends gibt es Gewitter mit Hagel bis in die Nacht "
       "hinein."}};
  br::layoutParts("Guten Morgen.", skip, &used);
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Kein WLAN seit 07:12. Die S2 um\u00a007:54 nach Dachau fällt aus.",
      used.c_str());
}

// Lengths of the sentence (2026-11-24): the band picks the forms so
// that the sentence fills half to about 85 % of its three lines; one part
// alone tells more, several get shorter, the event first.
void test_sentence_lengths() {
  const widgets::Part weather = {10, "Heute wird es sonnig, bis 16°.", "Heute wird es sonnig.",
                                 "Heute wird es sonnig, bis 16°. Am Abend noch 9°."};
  const widgets::Part event = {40, "Um 09:30 Zahnarzt Dr. Huber.", "09:30 Zahnarzt Dr. Huber.",
                               "Um 09:30 Zahnarzt Dr. Huber, danach um 14:00 Elternabend."};
  const widgets::Part cancellation = {20, "Die S2 um 07:54 nach Dachau fällt aus.",
                                      "S2 um 07:54 fällt aus.",
                                      "Die S2 um 07:54 nach Dachau fällt aus, die nächste fährt "
                                      "um 08:14."};
  std::string used;
  // The weather alone: the longer form.
  br::layoutParts("Guten Morgen.", {weather}, &used);
  TEST_ASSERT_EQUAL_STRING(("Guten Morgen. " + weather.longer).c_str(), used.c_str());
  // Weather and event: the event shorter, the weather keeps its temperature.
  br::layoutParts("Guten Morgen.", {weather, event}, &used);
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Heute wird es sonnig, bis\u00a016°. Um\u00a009:30 Zahnarzt Dr.\u00a0Huber.",
      used.c_str());
  TEST_ASSERT_TRUE(br::sentenceFill(used) >= br::kSentenceFillMinPercent &&
                   br::sentenceFill(used) <= br::kSentenceFillMaxPercent);
  // All three: all shorter, nothing left out.
  const br::SentenceLayout three =
      br::layoutParts("Guten Morgen.", {weather, cancellation, event}, &used);
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Heute wird es sonnig. S2 um\u00a007:54 fällt aus. 09:30 Zahnarzt "
      "Dr.\u00a0Huber.",
      used.c_str());
  TEST_ASSERT_TRUE(three.lines.size() <= 3);
  // The weather goes before a jam: a long weather sentence and the
  // jam do not fit together, the jam gives way (and then the greeting).
  const widgets::Part storm = {10,
                               "Es regnet bis etwa 12 Uhr – Kapuze statt Schirm. Sturmböen "
                               "möglich. Am Abend 11°."};
  const widgets::Part jam = {30, "9 min Stau auf der A99.", "A99: 9 min Stau."};
  br::layoutParts("Guten Morgen.", {storm, jam}, &used);
  TEST_ASSERT_EQUAL_STRING(storm.text.c_str(), used.c_str());
  // The event alone: the longer form rather than the
  // usual one below half.
  br::layoutParts("Guten Morgen.", {event}, &used);
  TEST_ASSERT_EQUAL_STRING(("Guten Morgen. " + event.longer).c_str(), used.c_str());
  // Nothing fits at all (a very long text): the part alone, without the
  // greeting, cut with "…" by the wrapping.
  std::string endless = "Regen";
  for (int i = 0; i < 40; i++) endless += " und Regen";
  br::layoutParts("Guten Morgen.", {{30, endless, "", "", ""}}, &used);
  TEST_ASSERT_EQUAL_STRING(endless.c_str(), used.c_str());
  // Nothing to say: the greeting alone.
  br::layoutParts("Guten Morgen und einen schönen Dienstag.", {}, &used);
  TEST_ASSERT_EQUAL_STRING("Guten Morgen und einen schönen Dienstag.", used.c_str());
  // The forms of a part, the longest first; equal ones only once.
  TEST_ASSERT_EQUAL_size_t(3, br::partForms(weather).size());
  TEST_ASSERT_EQUAL_size_t(1, br::partForms({30, "A.", "A.", ""}).size());
  // The greeting alone, by the time of day.
  const auto de = ui::Language::kGerman, en = ui::Language::kEnglish;
  TEST_ASSERT_EQUAL_STRING("Guten Morgen und einen schönen Dienstag.",
                           br::greetingAlone(br::Greeting::kMorning, 2, de).c_str());
  TEST_ASSERT_EQUAL_STRING("Noch einen schönen Freitag.",
                           br::greetingAlone(br::Greeting::kDay, 5, de).c_str());
  TEST_ASSERT_EQUAL_STRING("Einen schönen Sonntagabend.",
                           br::greetingAlone(br::Greeting::kEvening, 0, de).c_str());
  TEST_ASSERT_EQUAL_STRING("Good morning, have a nice Tuesday.",
                           br::greetingAlone(br::Greeting::kMorning, 2, en).c_str());
  TEST_ASSERT_EQUAL_STRING("Good afternoon, enjoy the rest of your Friday.",
                           br::greetingAlone(br::Greeting::kDay, 5, en).c_str());
  TEST_ASSERT_EQUAL_STRING("Have a nice Sunday evening.",
                           br::greetingAlone(br::Greeting::kEvening, 0, en).c_str());
}

// The night greeting: 00:00 to 03:59 "Ruhige Nacht." without
// the weekday, from 04:00 the morning, the evening up to 23:59.
void test_night_greeting() {
  struct Case {
    int64_t now;
    const char* de_alone;
    const char* en_alone;
    const char* de_greeting;
    const char* en_greeting;
  };
  const Case cases[] = {
      {kMidnight - 60, "Einen schönen Montagabend.", "Have a nice Monday evening.", "Guten Abend.",
       "Good evening."},
      {kMidnight, "Ruhige Nacht.", "Have a good night.", "Ruhige Nacht.", "Have a good night."},
      {kMidnight + 3 * 3600 + 59 * 60, "Ruhige Nacht.", "Have a good night.", "Ruhige Nacht.",
       "Have a good night."},
      {kMidnight + 4 * 3600, "Guten Morgen und einen schönen Dienstag.",
       "Good morning, have a nice Tuesday.", "Guten Morgen.", "Good morning."},
  };
  Band offline;
  offline.as_of = "23:40";
  for (const Case& c : cases) {
    widgets::DrawContext context;
    context.now_s = c.now;
    context.network_connected = true;
    context.language = ui::Language::kGerman;
    TEST_ASSERT_EQUAL_STRING(c.de_alone, bandSentence(context, Band{}).c_str());
    context.language = ui::Language::kEnglish;
    TEST_ASSERT_EQUAL_STRING(c.en_alone, bandSentence(context, Band{}).c_str());
    // With a part: the short greeting, followed by the part.
    context.network_connected = false;
    context.language = ui::Language::kGerman;
    TEST_ASSERT_EQUAL_STRING((std::string(c.de_greeting) +
                              " Keine Verbindung zum WLAN \u2013 die Angaben sind von 23:40.")
                                 .c_str(),
                             bandSentence(context, offline).c_str());
    context.language = ui::Language::kEnglish;
    TEST_ASSERT_EQUAL_STRING(
        (std::string(c.en_greeting) + " No Wi-Fi connection \u2013 the data is from 23:40.")
            .c_str(),
        bandSentence(context, offline).c_str());
  }
}

// The three forms of the parts (2026-11-24).
void test_part_forms() {
  const auto de = ui::Language::kGerman, en = ui::Language::kEnglish;
  // Cancellation: shorter without the destination, longer with the next
  // departure of the same line to the same destination.
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true),
                            departure("S2", "Erding", kMorning + 20 * 60, false),
                            departure("S2", "Dachau", kMorning + 32 * 60, false)};
  std::string shorter, longer;
  TEST_ASSERT_EQUAL_STRING("Die S2 um\u00a007:54 nach Dachau fällt aus.",
                           cancellationText(sections, kMorning, de, &shorter, &longer).c_str());
  TEST_ASSERT_EQUAL_STRING("S2 um\u00a007:54 fällt aus.", shorter.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Die S2 um\u00a007:54 nach Dachau fällt aus, die nächste fährt um\u00a008:14.",
      longer.c_str());
  cancellationText(sections, kMorning, en, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("S2 at\u00a007:54 cancelled.", shorter.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "The S2 at\u00a007:54 to Dachau is cancelled, the next one leaves at\u00a008:14.",
      longer.c_str());
  sections[0].departures.pop_back();  // no next one: no longer form
  cancellationText(sections, kMorning, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("", longer.c_str());

  // Weather: a look at the next time of day.
  const wx::Forecast f = forecast(course(4, 16), {0}, Condition::kOvercast, Condition::kClear);
  // Morning: the evening.
  TEST_ASSERT_EQUAL_STRING("Heute wird es sonnig, bis\u00a016°.",
                           br::weatherSentence(f, kMorning, de, &shorter, &longer).c_str());
  TEST_ASSERT_EQUAL_STRING("Heute wird es sonnig.", shorter.c_str());
  TEST_ASSERT_EQUAL_STRING("Heute wird es sonnig, bis\u00a016°. Am Abend noch\u00a012°.",
                           longer.c_str());
  br::weatherSentence(f, kMorning, en, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("Sunny today, up to 16°. Still 12° in the evening.", longer.c_str());
  // Afternoon: the sentence of tomorrow.
  br::weatherSentence(f, kMidnight + 13 * 3600, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING(
      "Sonnig bis zum Abend, dann\u00a012°. Morgen ein trockener Tag mit Sonne und Wolken, "
      "bis\u00a013°.",
      longer.c_str());
  // Evening (about tomorrow): the night.
  const int64_t evening = kMidnight + 20 * 3600 + 15 * 60;
  br::weatherSentence(f, evening, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING(
      "Morgen ein trockener Tag mit Sonne und Wolken, bis\u00a013°. Heute Nacht bis\u00a07°.",
      longer.c_str());
  br::weatherSentence(f, evening, en, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("A dry day with sun and clouds tomorrow, up to 13°. Down to 7° tonight.",
                           longer.c_str());

  // Event: the next timed event of the day after it.
  cal::Occurrences e(2);
  e[0].summary = "Zahnarzt";
  e[1].summary = "Elternabend";
  for (int i = 0; i < 2; i++) {
    e[i].first_day = e[i].last_day = cal::localDay(kMidnight + 12 * 3600);
    e[i].start = kMidnight + (i == 0 ? 9 * 3600 + 30 * 60 : 14 * 3600);
    e[i].end = e[i].start + 3600;
  }
  cal::DisplayConfig display;
  const std::string text = eventText(e, display, kMorning, false, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("Um\u00a009:30 Zahnarzt.", text.c_str());
  TEST_ASSERT_EQUAL_STRING("09:30 Zahnarzt.", shorter.c_str());
  TEST_ASSERT_EQUAL_STRING("Um\u00a009:30 Zahnarzt, danach um\u00a014:00 Elternabend.",
                           longer.c_str());
  eventText(e, display, kMorning, false, en, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("Zahnarzt at\u00a009:30, then Elternabend at\u00a014:00.",
                           longer.c_str());
  e.pop_back();  // only one event: no longer form
  eventText(e, display, kMorning, false, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING("", longer.c_str());
}

void test_cancellations() {
  const auto de = ui::Language::kGerman;
  std::vector<widgets::mvg::Section> sections(2);
  // Among the next two departures of each section (direction) for itself
  // (2026-10-28): two trains of the other direction come first, the
  // cancellation is still said.
  sections[0].departures = {departure("S2", "Dachau", kMorning + 20 * 60, true)};
  sections[1].departures = {departure("S2", "Erding", kMorning + 7 * 60, false),
                            departure("S2", "Markt Schwaben", kMorning + 12 * 60, false)};
  TEST_ASSERT_EQUAL_STRING("Die S2 um\u00a008:02 nach Dachau fällt aus.",
                           cancellationText(sections, kMorning, de).c_str());
  // Not the third departure of a section.
  sections[0].departures = {departure("S2", "Dachau", kMorning + 2 * 60, false),
                            departure("S2", "Dachau", kMorning + 10 * 60, false),
                            departure("S2", "Dachau", kMorning + 20 * 60, true)};
  TEST_ASSERT_EQUAL_STRING("", cancellationText(sections, kMorning, de).c_str());
  // At most one: the earliest of all sections.
  sections[0].departures = {departure("S2", "Dachau", kMorning + 20 * 60, true)};
  sections[1].departures = {departure("S2", "Erding", kMorning + 5 * 60, true)};
  TEST_ASSERT_EQUAL_STRING("The S2 at\u00a007:47 to Erding is cancelled.",
                           cancellationText(sections, kMorning, ui::Language::kEnglish).c_str());
  // Not more than an hour ahead, and not after it has left.
  sections[0].departures = {departure("S2", "Dachau", kMorning + 2 * 3600, true)};
  sections[1].departures = {departure("S2", "Erding", kMorning - 60, true)};
  TEST_ASSERT_EQUAL_STRING("", cancellationText(sections, kMorning, de).c_str());
}

// Trams and buses with their kind and article, S-Bahn by name.
void test_cancellation_line_names() {
  const auto de = ui::Language::kGerman, en = ui::Language::kEnglish;
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("19", "Pasing", kMorning + 3 * 60, true),
                            departure("19", "Pasing", kMorning + 13 * 60, false)};
  for (auto& d : sections[0].departures) d.transport = widgets::mvg::TransportType::kTram;
  std::string shorter, longer;
  TEST_ASSERT_EQUAL_STRING("Die Tram\u00a019 um\u00a007:45 nach Pasing fällt aus.",
                           cancellationText(sections, kMorning, de, &shorter, &longer).c_str());
  TEST_ASSERT_EQUAL_STRING("Tram\u00a019 um\u00a007:45 fällt aus.", shorter.c_str());
  TEST_ASSERT_EQUAL_STRING("Tram\u00a019 at\u00a007:45 to Pasing is cancelled.",
                           cancellationText(sections, kMorning, en).c_str());
  for (auto& d : sections[0].departures) {
    d.line = "56";
    d.transport = widgets::mvg::TransportType::kRegionalBus;
    d.bus = true;
  }
  cancellationText(sections, kMorning, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING(
      "Der Bus\u00a056 um\u00a007:45 nach Pasing fällt aus, der nächste fährt um\u00a007:55.",
      longer.c_str());
  TEST_ASSERT_EQUAL_STRING("Bus\u00a056 at\u00a007:45 cancelled.",
                           (cancellationText(sections, kMorning, en, &shorter), shorter).c_str());
  // The next one is named with the time the column shows (planned + delay).
  sections[0].departures[1].delay_minutes = 6;
  cancellationText(sections, kMorning, de, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING(
      "Der Bus\u00a056 um\u00a007:45 nach Pasing fällt aus, der nächste fährt um\u00a008:01.",
      longer.c_str());
}

// A widget adds its part to the sentence without any change to the band:
// BandView asks every source whose switch is on and whose
// data is fresh, and orders the parts by rank.
void test_band_part_of_any_source() {
  struct TestSource : widgets::DataSource {
    widgets::Part part;
    const char* id() const override { return "test"; }
    widgets::Part bandPart(const widgets::BandContext&) const override { return part; }
  };
  TestSource late, early, off, stale;
  late.part.rank = 25;
  late.part.text = "Später kommt der Test.";
  early.part.rank = 5;
  early.part.text = "Erst der Test.";
  off.part.text = "Schalter aus.";
  stale.part.text = "Alte Daten.";
  br::BandView view(nullptr, {{&late, true}, {&early, true}, {&off, false}, {&stale, true}});
  widgets::DrawContext context;
  context.now_s = kMorning;
  context.network_connected = true;
  const widgets::SourceStatus fresh{core::DataState::kFresh, kMorning};
  context.sources = {fresh, fresh, fresh, {core::DataState::kStale, kMorning - 3600}};
  ui::Bitmap drawn(800, 205), expected(800, 205);
  ui::BitmapCanvas canvas(drawn, 0, 0, 800, 205);
  view.draw(canvas, context);

  br::BandData data;
  data.parts = {late.part, early.part};
  TEST_ASSERT_EQUAL_STRING("Guten Morgen. Erst der Test. Später kommt der Test.",
                           br::bandSentence(context, data).c_str());
  ui::BitmapCanvas reference(expected, 0, 0, 800, 205);
  br::drawBand(reference, context, data);
  TEST_ASSERT_EQUAL_MEMORY(expected.data(), drawn.data(), expected.stride() * 205);
}

// Widgets whose updates fail: named after the offline part's rank, only with
// Wi-Fi (2026-10-28).
void test_failed_updates() {
  const auto de = ui::Language::kGerman, en = ui::Language::kEnglish;
  // The names come from the sources (DataSource::bandName()).
  struct : wx::Source {
    bool fetchForecast(const wx::Config&, JsonDocument&) override { return false; }
  } no_forecast;
  struct : widgets::mvg::Source {
    bool fetchDepartures(const widgets::mvg::Config&, JsonDocument&) override { return false; }
  } no_departures;
  struct : cal::Source {
    bool configured() const override { return false; }
    bool fetchCalendar(cal::Parser&) override { return false; }
  } no_calendar;
  const wx::WeatherSource weather({}, no_forecast);
  const widgets::mvg::MvgSource departures({}, no_departures);
  const cal::CalendarSource calendar(no_calendar);
  const auto failed = [](const widgets::DataSource& s, ui::Language language,
                         const std::string& as_of = "", bool settings = false) {
    return br::FailedSource{s.bandName(language), as_of, settings};
  };
  TEST_ASSERT_EQUAL_STRING("", br::failureText({}, de).c_str());
  TEST_ASSERT_EQUAL_STRING("Die Abfahrten lassen sich gerade nicht abrufen – Stand 07:41.",
                           br::failureText({failed(departures, de, "07:41")}, de).c_str());
  TEST_ASSERT_EQUAL_STRING("Das Wetter lässt sich gerade nicht abrufen.",
                           br::failureText({failed(weather, de)}, de).c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Wetter, Abfahrten und Kalender lassen sich gerade nicht abrufen.",
      br::failureText({failed(weather, de), failed(departures, de, "07:41"), failed(calendar, de)},
                      de)
          .c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Weather and calendar cannot be loaded right now.",
      br::failureText({failed(weather, en), failed(calendar, en)}, en).c_str());
  // A wrong calendar address.
  TEST_ASSERT_EQUAL_STRING("Der Kalender lässt sich nicht abrufen – bitte die Adresse prüfen.",
                           br::failureText({failed(calendar, de, "", true)}, de).c_str());
  TEST_ASSERT_EQUAL_STRING("The calendar cannot be loaded – please check its address.",
                           br::failureText({failed(calendar, en, "", true)}, en).c_str());
  widgets::DrawContext context;
  context.now_s = kMorning;
  context.network_connected = true;
  Band in;
  in.failed = {failed(departures, de, "07:41")};
  std::vector<widgets::Part> parts = sentenceParts(context, in);
  TEST_ASSERT_EQUAL_size_t(1, parts.size());
  TEST_ASSERT_EQUAL_STRING("Die Abfahrten lassen sich gerade nicht abrufen – Stand 07:41.",
                           parts[0].text.c_str());
  // Offline: only the Wi-Fi.
  context.network_connected = false;
  in.as_of = "07:12";
  parts = sentenceParts(context, in);
  TEST_ASSERT_EQUAL_size_t(1, parts.size());
  TEST_ASSERT_EQUAL_STRING("Keine Verbindung zum WLAN – die Angaben sind von 07:12.",
                           parts[0].text.c_str());
}

// Tomorrow from the first full hour after sunset, between 18 and 21 h
// (2026-10-28).
void test_evening_start_by_sunset() {
  auto withNight = [](int first_night_hour, int64_t midnight = kMidnight) {
    wx::Forecast f = forecast(course(7, 14), {0}, Condition::kClear, Condition::kClear, midnight);
    for (int h = 0; h < 24; h++) f.hours[h].day = h >= 7 && h < first_night_hour;
    return f;
  };
  TEST_ASSERT_EQUAL_INT(18, br::eveningStartHour(withNight(17), kMorning));  // winter: 16:20
  TEST_ASSERT_EQUAL_INT(20, br::eveningStartHour(withNight(20), kMorning));  // September
  TEST_ASSERT_EQUAL_INT(21, br::eveningStartHour(withNight(22), kMorning));  // June: 21:15
  wx::Forecast polar = withNight(24);
  TEST_ASSERT_EQUAL_INT(21, br::eveningStartHour(polar, kMorning));
  // Without hours of today: 18 h in winter time, 19 h in summer time
  // (2026-10-20 is summer time; 2026-11-20 winter time).
  wx::Forecast none = withNight(18);
  none.hours.clear();
  TEST_ASSERT_EQUAL_INT(19, br::eveningStartHour(none, kMorning));
  TEST_ASSERT_EQUAL_INT(18, br::eveningStartHour(none, kMorning + 31 * kDay));
  // In June at 20:15 the sentence is still about the evening, at 21 h about
  // tomorrow.
  const wx::Forecast june = withNight(22);
  TEST_ASSERT_TRUE(br::weatherPeriod(june, kMidnight + 20 * 3600 + 15 * 60) == br::Greeting::kDay);
  TEST_ASSERT_TRUE(br::weatherPeriod(june, kMidnight + 21 * 3600) == br::Greeting::kEvening);
  TEST_ASSERT_TRUE(br::weatherPeriod(june, kMidnight + 10 * 3600) == br::Greeting::kMorning);
}

// After sunset and before tomorrow: the evening, with the sky of now like the
// band picture (2026-10-28).
// From 18 h before sunset (summer) the greeting is "Guten Abend" already:
// the sentence says neither "Nachmittag" nor "Abend" again. "Es regnet bis
// in den Abend" became "Der Regen hält an", so "Am Abend" does not follow
// "Abend".
void test_no_evening_twice() {
  const auto lateSummer = [](Condition c, const std::vector<int>& rain) {
    wx::Forecast f = forecast(course(8, 16), rain, Condition::kRain, c);
    for (wx::Hour& h : f.hours) {
      core::LocalTime t;
      core::toLocalTime(h.time, t);
      h.day = t.hour >= 7 && t.hour <= 20;  // the first night hour is 21 h
    }
    return f;
  };
  const int64_t seven_pm = kMidnight + 19 * 3600 + 5 * 60;
  const std::string clear = text(lateSummer(Condition::kClear, {0}), seven_pm);
  TEST_ASSERT_EQUAL_STRING("Sonnig bis zum Sonnenuntergang, später\u00a014°.", clear.c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Sunny until sunset, 14° later.",
      text(lateSummer(Condition::kClear, {0}), seven_pm, ui::Language::kEnglish).c_str());
  const wx::Forecast wet = lateSummer(Condition::kOvercast, {80});
  TEST_ASSERT_EQUAL_STRING("Der Regen hält an – Schirm mit. Später\u00a014°.",
                           text(wet, seven_pm).c_str());
  TEST_ASSERT_EQUAL_STRING("Der Regen hält an – Schirm mit. Am Abend\u00a014°.",
                           text(wet, kMidnight + 13 * 3600).c_str());
  TEST_ASSERT_EQUAL_STRING("Rain for the rest of the day – take an umbrella. 14° in the evening.",
                           text(wet, kMidnight + 13 * 3600, ui::Language::kEnglish).c_str());
}

// The longer afternoon form looks at tomorrow; with the same weather as
// today only "Morgen ebenso".
void test_tomorrow_like_today() {
  // Today partly cloudy and dry; tomorrow's code partly cloudy (see forecast()).
  const wx::Forecast same =
      forecast(course(8, 16), {0}, Condition::kRain, Condition::kPartlyCloudy);
  std::string shorter, longer;
  const std::string full =
      br::weatherSentence(same, kMidnight + 13 * 3600, ui::Language::kGerman, &shorter, &longer);
  TEST_ASSERT_EQUAL_STRING((full + " Morgen ebenso, bis\u00a013°.").c_str(), longer.c_str());
  br::weatherSentence(same, kMidnight + 13 * 3600, ui::Language::kEnglish, &shorter, &longer);
  TEST_ASSERT_TRUE(longer.find(" Much the same tomorrow, up to 13°.") != std::string::npos);
  // Sunny today: tomorrow gets its own sentence.
  const wx::Forecast other = forecast(course(8, 16), {0}, Condition::kRain, Condition::kClear);
  br::weatherSentence(other, kMidnight + 13 * 3600, ui::Language::kGerman, &shorter, &longer);
  TEST_ASSERT_TRUE_MESSAGE(longer.find("ebenso") == std::string::npos, longer.c_str());
  TEST_ASSERT_TRUE_MESSAGE(longer.find(" Morgen ") != std::string::npos, longer.c_str());
}

void test_evening_after_sunset() {
  const std::string nb = "\u00a0";
  // Sunny afternoon, clear night from 17 h; at 17:30 the picture is the moon.
  wx::Forecast f =
      forecast(course(4, 11), {0}, Condition::kClear, Condition::kClear, kMidnight, false);
  for (int h = 0; h < 24; h++) f.hours[h].day = h >= 7 && h <= 16;
  const int64_t dusk = kMidnight + 17 * 3600 + 30 * 60;
  TEST_ASSERT_EQUAL_INT(18, br::eveningStartHour(f, dusk));
  TEST_ASSERT_TRUE(br::summarize(f, dusk).picture == ui::WeatherIcon::kMoon);
  const std::string t = text(f, dusk);
  TEST_ASSERT_TRUE_MESSAGE(t.find("Abend") != std::string::npos, t.c_str());
  TEST_ASSERT_TRUE_MESSAGE(t.find("Nachmittag") == std::string::npos, t.c_str());
  TEST_ASSERT_TRUE_MESSAGE(t.find("sonnig") == std::string::npos, t.c_str());
  // Fog now: a foggy evening, as the picture.
  f.current.condition = Condition::kFog;
  TEST_ASSERT_TRUE(br::summarize(f, dusk).picture == ui::WeatherIcon::kFog);
  TEST_ASSERT_TRUE_MESSAGE(text(f, dusk).find("eblig") != std::string::npos, text(f, dusk).c_str());
}

// Tomorrow: the weather word of the daily code (the symbol of the column),
// the times from the hours (2026-10-28).
void test_tomorrow_follows_the_daily_code() {
  const std::string nb = "\u00a0";
  const int64_t evening = kMidnight + 20 * 3600 + 15 * 60;
  // Fog in the daily code, only at night in the hours: "zeitweise".
  wx::Forecast fog = forecast(course(7, 14), {0});
  fog.days[1].condition = Condition::kFog;
  std::vector<Condition> sky(24, Condition::kClear);
  sky[22] = sky[23] = Condition::kFog;
  addTomorrow(fog, {0}, sky);
  for (size_t i = 24; i < fog.hours.size(); i++) {
    const int h = static_cast<int>(i) - 24;
    fog.hours[i].day = h >= 7 && h <= 17;
  }
  TEST_ASSERT_EQUAL_STRING(("Morgen zeitweise neblig, sonst trocken, bis" + nb + "13°.").c_str(),
                           text(fog, evening).c_str());
  // Sunny code with dense morning fog in the hours: the code wins, no fog.
  wx::Forecast clear = forecast(course(7, 14), {0});
  clear.days[1].condition = Condition::kClear;
  std::vector<Condition> morning_fog(24, Condition::kClear);
  for (int h = 0; h <= 10; h++) morning_fog[h] = Condition::kFog;
  addTomorrow(clear, {0}, morning_fog);
  TEST_ASSERT_TRUE(text(clear, evening).find("Nebel") == std::string::npos);
  TEST_ASSERT_TRUE(text(clear, evening).find("sonn") != std::string::npos ||
                   text(clear, evening).find("Sonne") != std::string::npos);
  // Likely rain in the hours, but a dry code (cloud in the column): no
  // umbrella, only "vielleicht".
  wx::Forecast wet = forecast(course(7, 14), {0});
  wet.days[1].condition = Condition::kOvercast;
  std::vector<int> rain(24, 0);
  for (int h = 10; h < 24; h++) rain[h] = 80;
  addTomorrow(wet, rain, {Condition::kOvercast});
  TEST_ASSERT_EQUAL_STRING(
      ("Morgen ab 10" + nb + "Uhr vielleicht Regen, bis" + nb + "13°.").c_str(),
      text(wet, evening).c_str());
  // Rain in the code, but not from 6 to 22 h: rain "zeitweise".
  wx::Forecast night_rain = forecast(course(7, 14), {0});
  night_rain.days[1].condition = Condition::kRain;
  addTomorrow(night_rain, {0}, {Condition::kOvercast});
  TEST_ASSERT_EQUAL_STRING(("Morgen zeitweise Regen, sonst trocken, bis" + nb + "13°.").c_str(),
                           text(night_rain, evening).c_str());
}

// The three wordings of an event; a full stop unless the
// title ends with "…".
std::vector<std::string> eventForms(bool timed, bool tomorrow, bool english,
                                    const std::string& title, const std::string& time = "") {
  const std::string at = english ? "at " + time : "um " + time;
  std::vector<std::string> f;
  if (!english) {
    if (timed && !tomorrow)
      f = {"Um " + time + " " + title, "Heute " + at + ": " + title,
           "Als Nächstes " + at + ": " + title};
    if (timed && tomorrow)
      f = {"Morgen " + at + " " + title, "Morgen als Erstes " + at + ": " + title,
           "Für morgen vorgemerkt: " + time + " " + title};
    if (!timed && !tomorrow)
      f = {"Heute: " + title, "Heute ganztägig: " + title, "Den ganzen Tag: " + title};
    if (!timed && tomorrow)
      f = {"Morgen: " + title, "Morgen ganztägig: " + title, "Morgen den ganzen Tag: " + title};
  } else {
    if (timed && !tomorrow)
      f = {title + " " + at, "Next up " + at + ": " + title, "Coming up " + at + ": " + title};
    if (timed && tomorrow)
      f = {"Tomorrow " + at + ": " + title, title + " tomorrow " + at,
           "First thing tomorrow, " + time + ": " + title};
    if (!timed && !tomorrow)
      f = {"Today: " + title, "All day today: " + title, "On the calendar today: " + title};
    if (!timed && tomorrow)
      f = {"Tomorrow: " + title, "All day tomorrow: " + title, "Coming up tomorrow: " + title};
  }
  const std::string ellipsis = "…";
  for (std::string& t : f) {
    if (t.size() < ellipsis.size() ||
        t.compare(t.size() - ellipsis.size(), ellipsis.size(), ellipsis) != 0)
      t += ".";
  }
  return f;
}

void assertOneOf(const std::string& text, const std::vector<std::string>& forms) {
  TEST_ASSERT_TRUE_MESSAGE(std::find(forms.begin(), forms.end(), text) != forms.end(),
                           text.c_str());
}

void test_event_sentence() {
  // The next event of today that has not begun; in the evening the first
  // one of tomorrow (2026-11-16). The wording changes (see
  // test_event_wordings); here: which event.
  const cal::Occurrences week = occurrences("week.ics", kMorning);
  const cal::DisplayConfig display;
  const auto text = [&](int64_t now, bool tomorrow) {
    return eventText(week, display, now, tomorrow, ui::Language::kGerman);
  };
  assertOneOf(text(kMorning, false), eventForms(true, false, false, "Team-Standup", "08:30"));
  assertOneOf(text(kMidnight + 14 * 3600, false),
              eventForms(true, false, false, "Zahnarzt", "17:15"));
  // The dentist has begun and nothing else follows today: nothing.
  TEST_ASSERT_EQUAL_STRING("", text(kMidnight + 17 * 3600 + 30 * 60, false).c_str());
  // Tomorrow: the timed event before the all-day one ("Papiertonne").
  assertOneOf(text(kMidnight + 20 * 3600, true),
              eventForms(true, true, false, "Kino mit Lena", "18:30"));
  // Only an all-day event on the day.
  assertOneOf(text(kMorning + 4 * kDay, false), eventForms(false, false, false, "Geburtstag Oma"));
  assertOneOf(text(kMidnight + 3 * kDay + 20 * 3600, true),
              eventForms(false, true, false, "Geburtstag Oma"));
  assertOneOf(eventText(week, display, kMidnight + 20 * 3600, true, ui::Language::kEnglish),
              eventForms(true, true, true, "Kino mit Lena", "18:30"));
  // The settings of the column apply: words left out, no all-day events.
  cal::DisplayConfig without = display;
  without.exclude = {"STANDUP"};  // stored in capitals
  assertOneOf(eventText(week, without, kMorning, false, ui::Language::kGerman),
              eventForms(true, false, false, "Mittagessen mit Jonas", "12:30"));
  without.all_day = false;
  TEST_ASSERT_EQUAL_STRING(
      "", eventText(week, without, kMorning + 4 * kDay, false, ui::Language::kGerman).c_str());

  // An event of several days is named on its first day only.
  cal::Occurrences trip(1);
  trip[0].all_day = true;
  trip[0].first_day = cal::localDay(kMorning) - 1;
  trip[0].last_day = trip[0].first_day + 3;
  trip[0].start = kMidnight - kDay;
  trip[0].end = kMidnight + 3 * kDay;
  trip[0].summary = "Urlaub";
  TEST_ASSERT_EQUAL_STRING(
      "", eventText(trip, display, kMorning, false, ui::Language::kGerman).c_str());
  assertOneOf(eventText(trip, display, kMorning - kDay, false, ui::Language::kGerman),
              eventForms(false, false, false, "Urlaub"));

  // In the band: last part, after the weather; off with the switch.
  widgets::DrawContext context;
  context.network_connected = true;
  context.now_s = kMorning;
  const wx::Forecast dry = forecast(course(7, 14), rainFrom(0, 0));
  Band data;
  data.forecast = &dry;
  data.events = &week;
  const std::string sentence = bandSentence(context, data);
  TEST_ASSERT_TRUE(sentence.size() > 30);
  TEST_ASSERT_EQUAL_size_t(sentence.size() - std::strlen("Um\u00a008:30 Team-Standup."),
                           sentence.find("Um\u00a008:30 Team-Standup."));
  data.event_sentence = false;
  TEST_ASSERT_EQUAL_size_t(std::string::npos, bandSentence(context, data).find("Team-Standup"));
}

void test_event_wordings() {
  // Every wording once: the choice moves on by one every
  // day, so three days in a row give all three; each has a shorter form
  // with the title cut to 260 px; German and English.
  const std::string title = "Jahresgespräch mit der Abteilungsleitung über die Planung";
  const cal::DisplayConfig display;
  for (int english = 0; english < 2; english++) {
    const ui::Language lang = english ? ui::Language::kEnglish : ui::Language::kGerman;
    const std::string cut = "Jahresgespr\u2026";
    for (int timed = 0; timed < 2; timed++) {
      for (int tomorrow = 0; tomorrow < 2; tomorrow++) {
        std::vector<std::string> seen, shorter_seen;
        for (int day = 0; day < 3; day++) {
          const int64_t midnight = kMidnight + day * kDay;
          // Now: 07:42, or 20:00 for tomorrow's event.
          const int64_t now = midnight + (tomorrow ? 20 * 3600 : 7 * 3600 + 42 * 60);
          const int64_t event_day = midnight + (tomorrow ? kDay : 0);
          cal::Occurrences e(1);
          e[0].summary = title;
          e[0].all_day = !timed;
          e[0].first_day = e[0].last_day = cal::localDay(event_day + 12 * 3600);
          e[0].start = timed ? event_day + 9 * 3600 + 15 * 60 : event_day;
          e[0].end = timed ? e[0].start + 3600 : event_day + kDay;
          std::string shortest;
          seen.push_back(eventText(e, display, now, tomorrow, lang, nullptr, nullptr, &shortest));
          shorter_seen.push_back(shortest);
        }
        std::vector<std::string> want = eventForms(timed, tomorrow, english, title, "09:15");
        // The shortest form (title cut) is the same for every wording
        // (2026-11-24).
        const std::string want_short =
            timed ? (tomorrow ? (english ? "Tomorrow 09:15 " : "Morgen 09:15 ") : "09:15 ") + cut
                  : (tomorrow ? (english ? "Tomorrow: " : "Morgen: ")
                              : (english ? "Today: " : "Heute: ")) +
                        cut;
        for (size_t i = 0; i < 3; i++) {
          assertOneOf(seen[i], want);
          TEST_ASSERT_EQUAL_STRING(want_short.c_str(), shorter_seen[i].c_str());
        }
        std::sort(seen.begin(), seen.end());
        std::sort(want.begin(), want.end());
        TEST_ASSERT_TRUE_MESSAGE(seen == want, want[0].c_str());
      }
    }
  }
  // English: the title first ("Kino mit Lena at 18:30.").
  cal::Occurrences cinema(1);
  cinema[0].summary = "Kino mit Lena";
  cinema[0].start = kMidnight + 18 * 3600 + 30 * 60;
  cinema[0].end = cinema[0].start + 7200;
  cinema[0].first_day = cinema[0].last_day = cal::localDay(kMorning);
  bool title_first = false;
  for (int day = 0; day < 3; day++) {
    cinema[0].start = kMidnight + day * kDay + 18 * 3600 + 30 * 60;
    cinema[0].end = cinema[0].start + 7200;
    cinema[0].first_day = cinema[0].last_day = cal::localDay(kMorning + day * kDay);
    title_first |= eventText(cinema, display, kMorning + day * kDay, false,
                             ui::Language::kEnglish) == "Kino mit Lena at 18:30.";
  }
  TEST_ASSERT_TRUE(title_first);
}

void test_wordings_change_every_day() {
  // The weather sentence too (2026-11-16: with three wordings the same one
  // was chosen every day): the same sunny morning one day later.
  const wx::Forecast sunny =
      forecast(course(7, 14), rainFrom(0, 0), Condition::kClear, Condition::kClear);
  wx::Forecast next = sunny;
  for (wx::Hour& h : next.hours) h.time += kDay;
  for (wx::Day& d : next.days) d.time += kDay;
  next.current.time += kDay;
  const std::string a = br::weatherSentence(sunny, kMorning, ui::Language::kGerman);
  const std::string b = br::weatherSentence(next, kMorning + kDay, ui::Language::kGerman);
  TEST_ASSERT_TRUE_MESSAGE(a != b, a.c_str());
}

void test_preview_band_switches() {
  // The band switches of the widgets: the weather without its sentence
  // (the picture stays), the departures without their cancellations, and a
  // placeholder where the weather is not there at all.
  ui::Bitmap bitmap(800, 3 * 205 + 2 * 10);
  bitmap.clear(ui::Color::kWhite);
  const wx::Forecast wet =
      forecast(course(7, 14), rainFrom(14, 80), Condition::kRain, Condition::kRain);
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true)};
  widgets::DrawContext context;
  context.network_connected = true;
  context.now_s = kMorning;

  Band no_sentence;  // weather switch off: greeting, cancellation, picture
  no_sentence.forecast = &wet;
  no_sentence.weather_sentence = false;
  no_sentence.departures = &sections;
  ui::BitmapCanvas first(bitmap, 0, 0, 800, 205);
  drawBand(first, context, no_sentence);
  const std::string with_cancellation = bandSentence(context, no_sentence);
  TEST_ASSERT_NOT_NULL(std::strstr(with_cancellation.c_str(), "S2"));
  TEST_ASSERT_NULL(std::strstr(with_cancellation.c_str(), "Regen"));

  Band no_cancellations = no_sentence;  // departures switch off: weather only
  no_cancellations.weather_sentence = true;
  no_cancellations.departures_sentence = false;
  ui::BitmapCanvas second(bitmap, 0, 215, 800, 205);
  drawBand(second, context, no_cancellations);
  TEST_ASSERT_NULL(std::strstr(bandSentence(context, no_cancellations).c_str(), "S2"));
  TEST_ASSERT_NOT_NULL(std::strstr(bandSentence(context, no_cancellations).c_str(), "Regen"));

  Band missing;  // no weather on the screen: the placeholder
  ui::BitmapCanvas third(bitmap, 0, 430, 800, 205);
  drawBand(third, context, missing);
  // Nothing else to say: the longer greeting (2026-11-24).
  TEST_ASSERT_EQUAL_STRING("Guten Morgen und einen schönen Dienstag.",
                           bandSentence(context, missing).c_str());
  check(bitmap, "briefing_band_switches");
}

// Reference: the band with one, two and three parts and with nothing to
// say (2026-11-24): one part tells more, several get shorter.
void test_preview_band_lengths() {
  ui::Bitmap bitmap(800, 4 * 205 + 3 * 10);
  bitmap.clear(ui::Color::kWhite);
  const wx::Forecast f = forecast(course(4, 16), {0}, Condition::kOvercast, Condition::kClear);
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true),
                            departure("S2", "Dachau", kMorning + 32 * 60, false)};
  cal::Occurrences e(2);
  e[0].summary = "Zahnarzt Huber";
  e[1].summary = "Elternabend";
  for (int i = 0; i < 2; i++) {
    e[i].first_day = e[i].last_day = cal::localDay(kMidnight + 12 * 3600);
    e[i].start = kMidnight + (i == 0 ? 9 * 3600 + 30 * 60 : 14 * 3600);
    e[i].end = e[i].start + 3600;
  }
  widgets::DrawContext context;
  context.now_s = kMorning;
  context.network_connected = true;
  std::vector<std::string> sentences;
  for (int i = 0; i < 4; i++) {
    Band data;
    data.forecast = &f;
    data.weather_sentence = i < 3;
    if (i == 1 || i == 2) data.events = &e;
    if (i == 2) data.departures = &sections;
    ui::BitmapCanvas canvas(bitmap, 0, i * 215, 800, 205);
    drawBand(canvas, context, data);
    const std::vector<widgets::Part> parts = sentenceParts(context, data);
    std::string used;
    br::layoutParts(parts.empty() ? "Guten Morgen und einen schönen Dienstag." : "Guten Morgen.",
                    parts, &used);
    sentences.push_back(used);
  }
  check(bitmap, "briefing_band_lengths");
  TEST_ASSERT_EQUAL_STRING("Guten Morgen. Heute wird es sonnig, bis 16°. Am Abend noch 12°.",
                           sentences[0].c_str());
  // Two parts: the event shorter, the weather as usual (up to 85 %);
  // three: all shorter, the title is not cut.
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Heute wird es sonnig, bis\u00a016°. Um\u00a009:30 Zahnarzt Huber.",
      sentences[1].c_str());
  TEST_ASSERT_EQUAL_STRING(
      "Guten Morgen. Heute wird es sonnig. S2 um\u00a007:54 fällt aus. 09:30 Zahnarzt Huber.",
      sentences[2].c_str());
  TEST_ASSERT_EQUAL_STRING("Guten Morgen und einen schönen Dienstag.", sentences[3].c_str());
}

// --- Jams of the route widget in the band -------------------------------------------

namespace rt = widgets::route;

rt::Trip tripWith(int delay_s, std::vector<rt::Jam> jams, bool closure = false,
                  const std::string& closure_road = "") {
  rt::Trip trip;
  trip.routes.resize(1);
  trip.routes[0].delay_s = delay_s;
  trip.routes[0].travel_s = 38 * 60;
  trip.routes[0].jams = std::move(jams);
  trip.routes[0].closure = closure;
  trip.routes[0].closure_road = closure_road;
  return trip;
}

rt::Jam jamOn(const char* road, int delay_s) {
  rt::Jam j;
  j.delay_s = delay_s;
  j.road = road;
  return j;
}

std::vector<std::string> trafficForms(const rt::Trip& trip, ui::Language language) {
  std::string shorter, longer, shortest;
  const std::string text = trafficText(trip, language, &shorter, &longer, &shortest);
  return {longer, text, shorter, shortest};
}

void assertForms(const std::vector<const char*>& expected, const std::vector<std::string>& got) {
  for (size_t i = 0; i < expected.size(); i++)
    TEST_ASSERT_EQUAL_STRING(expected[i], got[i].c_str());
}

void test_traffic_texts() {
  const auto de = ui::Language::kGerman;
  // Below 5 minutes nothing (also with drawn jams), from 5 minutes the jam.
  TEST_ASSERT_EQUAL_STRING("", trafficText(tripWith(299, {jamOn("A99", 299)}), de).c_str());
  TEST_ASSERT_EQUAL_STRING("", trafficText(rt::Trip{}, de).c_str());
  assertForms({"9 Minuten Stau auf der A99.", "9 min Stau auf der A99.", "A99: 9 min Stau.", ""},
              trafficForms(tripWith(540, {jamOn("A99", 400), jamOn("A99", 140)}), de));
  // Several roads: "vor allem" with the road of the largest jam.
  assertForms({"9 Minuten Stau, vor allem auf der A99.", "9 min Stau, vor allem auf der A99.",
               "A99: 9 min Stau."},
              trafficForms(tripWith(530, {jamOn("B471", 150), jamOn("A99", 300)}), de));
  // Only small jams (none drawn): no road.
  assertForms({"5 Minuten Stau unterwegs.", "5 min Stau unterwegs.", "", ""},
              trafficForms(tripWith(310, {}), de));
  // Street names: the article by the ending; unknown: no place, but the
  // short form names the street.
  assertForms({"12 Minuten Stau auf dem Mittleren Ring."},
              trafficForms(tripWith(720, {jamOn("Mittlerer Ring", 720)}), de));
  assertForms({"12 Minuten Stau auf der Leopoldstraße."},
              trafficForms(tripWith(720, {jamOn("Leopoldstraße", 720)}), de));
  assertForms({"12 Minuten Stau auf dem Frankfurter Ring."},
              trafficForms(tripWith(720, {jamOn("Frankfurter Ring", 720)}), de));
  assertForms({"12 Minuten Stau unterwegs.", "12 min Stau unterwegs.", "Am Hart: 12 min Stau."},
              trafficForms(tripWith(720, {jamOn("Am Hart", 720)}), de));
  // At most 99 minutes.
  assertForms({"99 Minuten Stau auf der A99."},
              trafficForms(tripWith(7200, {jamOn("A99", 7200)}), de));
  // A closure on the route, with and without a jam.
  assertForms({"Sperrung auf der A99, 9 Minuten Stau.", "Sperrung auf der A99.", "A99 gesperrt.",
               "Sperrung."},
              trafficForms(tripWith(540, {jamOn("A99", 540)}, true, "A99"), de));
  assertForms({"", "Sperrung auf der Strecke.", "", "Sperrung."},
              trafficForms(tripWith(0, {}, true), de));
  // English.
  const auto en = ui::Language::kEnglish;
  assertForms({"A 9-minute delay on the A99.", "9 min delay on the A99.", "A99: 9 min delay.", ""},
              trafficForms(tripWith(540, {jamOn("A99", 540)}), en));
  assertForms({"A 9-minute delay, mostly on Leopoldstraße."},
              trafficForms(tripWith(540, {jamOn("Leopoldstraße", 400), jamOn("", 140)}), en));
  assertForms({"Road closed on the A99, 9 min delay.", "Road closed on the A99.", "A99 closed.",
               "Road closed."},
              trafficForms(tripWith(540, {}, true, "A99"), en));
}

// The jam comes after the weather and a cancellation; alone it takes
// its long form, with others a shorter one.
void test_preview_band_traffic() {
  ui::Bitmap bitmap(800, 3 * 205 + 2 * 10);
  bitmap.clear(ui::Color::kWhite);
  const wx::Forecast f = forecast(course(4, 16), {0}, Condition::kOvercast, Condition::kClear);
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true),
                            departure("S2", "Dachau", kMorning + 32 * 60, false)};
  cal::Occurrences e(1);
  e[0].summary = "Zahnarzt Huber";
  e[0].first_day = e[0].last_day = cal::localDay(kMidnight + 12 * 3600);
  e[0].start = kMidnight + 9 * 3600 + 30 * 60;
  e[0].end = e[0].start + 3600;
  const rt::Trip trip = tripWith(540, {jamOn("A99", 400), jamOn("A99", 140)});
  widgets::DrawContext context;
  context.now_s = kMorning;
  context.network_connected = true;
  std::vector<std::string> sentences;
  for (int i = 0; i < 3; i++) {
    Band data;
    data.trip = &trip;
    data.weather_sentence = false;
    if (i >= 1) data.forecast = &f;
    if (i >= 1) data.weather_sentence = true;
    if (i == 2) {
      data.departures = &sections;
      data.events = &e;
    }
    ui::BitmapCanvas canvas(bitmap, 0, i * 215, 800, 205);
    drawBand(canvas, context, data);
    std::string used;
    br::layoutParts("Guten Morgen.", sentenceParts(context, data), &used);
    sentences.push_back(used);
  }
  check(bitmap, "briefing_band_traffic");
  TEST_ASSERT_EQUAL_STRING("Guten Morgen. 9 Minuten Stau auf der A99.", sentences[0].c_str());
  TEST_ASSERT_TRUE(sentences[1].find("A99") != std::string::npos);
  // The weather first, then the cancellation, then the jam.
  const auto before = [](const std::string& text, const char* first, const char* second) {
    const size_t a = text.find(first), b = text.find(second);
    TEST_ASSERT_TRUE_MESSAGE(a != std::string::npos, (first + (" missing: " + text)).c_str());
    TEST_ASSERT_TRUE_MESSAGE(b != std::string::npos, (second + (" missing: " + text)).c_str());
    TEST_ASSERT_TRUE_MESSAGE(a < b, text.c_str());
  };
  before(sentences[1], "sonnig", "Stau");
  before(sentences[2], "sonnig", "fällt aus");
  before(sentences[2], "fällt aus", "Stau");
  // Without the switch nothing about the traffic.
  Band off;
  off.trip = &trip;
  off.traffic_sentence = false;
  TEST_ASSERT_TRUE(bandSentence(context, off).find("Stau") == std::string::npos);
}

void test_preview_band_topics() {
  ui::Bitmap bitmap(800, 3 * 205 + 2 * 10);
  bitmap.clear(ui::Color::kWhite);
  std::vector<int> rain = rainFrom(14, 80);
  const wx::Forecast wet = forecast(course(7, 14), rain, Condition::kRain, Condition::kRain);
  const wx::Forecast dry = forecast(course(4, 11), {0}, Condition::kOvercast, Condition::kClear);
  wx::Forecast cold = forecast(course(9, 16), {0}, Condition::kOvercast, Condition::kPartlyCloudy,
                               kMidnight, false);
  cold.days[1].high = 5;
  std::vector<widgets::mvg::Section> sections(1);
  sections[0].departures = {departure("S2", "Dachau", kMorning + 12 * 60, true)};

  widgets::DrawContext context;
  context.network_connected = true;
  // Morning: rain from 14 h.
  Band a;
  a.forecast = &wet;
  context.now_s = kMorning;
  ui::BitmapCanvas first(bitmap, 0, 0, 800, 205);
  drawBand(first, context, a);
  // Morning: a cancellation, then the dry day.
  Band b;
  b.forecast = &dry;
  b.departures = &sections;
  ui::BitmapCanvas second(bitmap, 0, 215, 800, 205);
  drawBand(second, context, b);
  // Evening in English: much colder tomorrow.
  Band c;
  c.forecast = &cold;
  context.now_s = kMidnight + 20 * 3600;
  context.language = ui::Language::kEnglish;
  ui::BitmapCanvas third(bitmap, 0, 430, 800, 205);
  drawBand(third, context, c);
  check(bitmap, "briefing_band_topics");
  TEST_ASSERT_EQUAL_STRING("Good evening. Much colder tomorrow: at most 5°, partly cloudy.",
                           bandSentence(context, c).c_str());
}

// --- Intensity, hail and wind in the band -------------------------------------------

// The forecast() helper with a WMO code and gusts in the given hours.
void setHours(wx::Forecast& f, int first, int last, int code, int gust) {
  for (wx::Hour& h : f.hours) {
    core::LocalTime t;
    core::toLocalTime(h.time, t);
    if (h.time < kMidnight + kDay && t.hour >= first && t.hour <= last) {
      if (code >= 0) h.code = static_cast<int16_t>(code);
      if (gust >= 0) h.gust = static_cast<int16_t>(gust);
    }
  }
}

constexpr int64_t kSnowDay = 1770678000;  // 2026-02-10 00:00 CET, rules_snow_storm.json

// Bands with wind: the saved snow storm in the morning, rain with
// gale-force gusts at noon, a dry stormy morning, and the evening before the
// hurricane-force gusts.
void test_preview_bands_wind() {
  ui::Bitmap bitmap(800, 4 * 205 + 3 * 10);
  bitmap.clear(ui::Color::kWhite);
  const wx::Forecast saved = savedForecast("rules_snow_storm.json");
  wx::Forecast wet = forecast(course(8, 12), rainFrom(13, 85), Condition::kRain, Condition::kRain);
  setHours(wet, 13, 23, 63, 80);
  wx::Forecast dry = forecast(course(5, 9), {0}, Condition::kOvercast, Condition::kOvercast);
  setHours(dry, 10, 16, -1, 75);
  const struct {
    const wx::Forecast* forecast;
    int64_t now;
  } cases[] = {{&saved, kSnowDay + 7 * 3600 + 10 * 60},
               {&wet, kMidnight + 12 * 3600 + 5 * 60},
               {&dry, kMorning},
               {&saved, kSnowDay + 21 * 3600}};
  for (int i = 0; i < 4; i++) {
    widgets::DrawContext context;
    context.now_s = cases[i].now;
    context.language = ui::Language::kGerman;
    context.network_connected = true;
    ui::BitmapCanvas canvas(bitmap, 0, i * 215, 800, 205);
    Band data;
    data.forecast = cases[i].forecast;
    drawBand(canvas, context, data);
  }
  check(bitmap, "briefing_bands_wind");
}

void test_band_picture_intensity_hail_wind() {
  using W = ui::WeatherIcon;
  const auto temps = course(7, 14);
  const auto picture = [](const wx::Forecast& f, int64_t now = kMorning) {
    return static_cast<int>(br::summarize(f, now).picture);
  };
  // Rain from 16 h: the strongest code of the likely hours.
  wx::Forecast rain = forecast(temps, rainFrom(16, 80), Condition::kRain);
  setHours(rain, 16, 23, 61, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kRainLight), picture(rain));
  setHours(rain, 18, 18, 65, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kRainHeavy), picture(rain));
  // Only possible (below 70 %) heavy rain does not count.
  wx::Forecast mixed = forecast(temps, rainFrom(16, 80), Condition::kRain);
  setHours(mixed, 16, 23, 61, -1);
  mixed.hours[12].code = 65;
  mixed.hours[12].rain_probability = 50;
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kRainLight), picture(mixed));
  // Snow: light (71) as the flake, heavy (75) with three flakes.
  wx::Forecast snow = forecast(course(-4, 1), rainFrom(15, 75), Condition::kSnow, Condition::kSnow);
  setHours(snow, 15, 23, 71, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSnow), picture(snow));
  setHours(snow, 20, 20, 75, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSnowHeavy), picture(snow));
  // Thunderstorm with hail.
  wx::Forecast storm = forecast(temps, rainFrom(14, 80), Condition::kThunder);
  setHours(storm, 14, 23, 95, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kThunder), picture(storm));
  setHours(storm, 15, 15, 96, -1);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kThunderHail), picture(storm));
  // Gale-force gusts (65 km/h) ahead: the windsock for a dry day, with
  // driven rain instead of the umbrella, the flake with wind lines; a
  // thunderstorm stays.
  wx::Forecast dry = forecast(temps, {0}, Condition::kOvercast, Condition::kClear);
  setHours(dry, 0, 23, -1, 64);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSun), picture(dry));
  setHours(dry, 15, 15, -1, 65);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kWindSock), picture(dry));
  // Gusts that are over (before now) do not count.
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSun), picture(dry, kMidnight + 16 * 3600));
  setHours(rain, 12, 12, -1, 80);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kStormRain), picture(rain));
  setHours(snow, 12, 12, -1, 80);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSnowWind), picture(snow));
  setHours(storm, 12, 12, -1, 80);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kThunderHail), picture(storm));
  // Rain only possible with a storm: the windsock.
  wx::Forecast maybe = forecast(temps, rainFrom(14, 50), Condition::kRain, Condition::kRain);
  setHours(maybe, 12, 12, -1, 70);
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kWindSock), picture(maybe));
  // The saved snow storm: snow from 6 h, gusts of 75 km/h from 17 h.
  const wx::Forecast saved = savedForecast("rules_snow_storm.json");
  TEST_ASSERT_EQUAL_INT(static_cast<int>(W::kSnowWind), picture(saved, kSnowDay + 7 * 3600));
}

void test_wind_sentence() {
  const auto temps = course(7, 14);
  // Below 50 km/h: nothing; from 50 only in the full form.
  wx::Forecast f = forecast(temps, {0}, Condition::kOvercast, Condition::kOvercast);
  setHours(f, 0, 23, -1, 49);
  TEST_ASSERT_TRUE(text(f, kMorning).find("Böen") == std::string::npos);
  setHours(f, 13, 13, -1, 50);
  std::string shorter;
  const std::string windy = br::weatherSentence(f, kMorning, ui::Language::kGerman, &shorter);
  const std::string end = " Dazu kräftige Böen.";
  TEST_ASSERT_TRUE(windy.size() > end.size());
  TEST_ASSERT_EQUAL_STRING(end.c_str(), windy.substr(windy.size() - end.size()).c_str());
  TEST_ASSERT_TRUE(shorter.empty() || shorter.find("Böen") == std::string::npos);
  // From 65: gale-force gusts, also in the shorter form; from 105 the warning.
  setHours(f, 13, 13, -1, 70);
  const std::string stormy = br::weatherSentence(f, kMorning, ui::Language::kGerman, &shorter);
  TEST_ASSERT_TRUE(stormy.find(" Sturmböen möglich.") != std::string::npos);
  TEST_ASSERT_TRUE(shorter.empty() || shorter.find("Sturmböen") != std::string::npos);
  setHours(f, 13, 13, -1, 105);
  TEST_ASSERT_TRUE(text(f, kMorning).find("Achtung, orkanartige Böen.") != std::string::npos);
  TEST_ASSERT_TRUE(
      text(f, kMorning, ui::Language::kEnglish).find("Beware of hurricane-force gusts.") !=
      std::string::npos);
  // Rain and storm: a hood instead of the umbrella.
  wx::Forecast wet = forecast(temps, rainFrom(16, 80), Condition::kRain);
  TEST_ASSERT_TRUE(text(wet, kMorning).find("– Schirm mit.") != std::string::npos);
  setHours(wet, 17, 17, -1, 80);
  const std::string hood = text(wet, kMorning);
  TEST_ASSERT_TRUE(hood.find("– Kapuze statt Schirm.") != std::string::npos);
  TEST_ASSERT_TRUE(hood.find("Schirm mit") == std::string::npos);
  TEST_ASSERT_TRUE(text(wet, kMorning, ui::Language::kEnglish).find("a hood, not an umbrella") !=
                   std::string::npos);
  // Evening: the gusts of tomorrow (6 to 22 h), not those left today.
  const wx::Forecast saved = savedForecast("rules_snow_storm.json");
  const std::string evening = text(saved, kSnowDay + 21 * 3600);
  TEST_ASSERT_TRUE_MESSAGE(evening.find(" Orkanartige Böen möglich.") != std::string::npos,
                           evening.c_str());
  // The morning of the saved storm: snow, gusts of 75 km/h from 17 h.
  const std::string morning = text(saved, kSnowDay + 7 * 3600);
  TEST_ASSERT_TRUE_MESSAGE(morning.find("Sturmböen möglich.") != std::string::npos,
                           morning.c_str());
  TEST_ASSERT_EQUAL_STRING("", br::windText(49, false, ui::Language::kGerman).c_str());
  // Tomorrow without a second "Morgen": the sentence about tomorrow says it.
  TEST_ASSERT_EQUAL_STRING("Sturmböen möglich.",
                           br::windText(65, true, ui::Language::kGerman).c_str());
  TEST_ASSERT_EQUAL_STRING("Hurricane-force gusts possible.",
                           br::windText(105, true, ui::Language::kEnglish).c_str());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_greeting_by_time_of_day);
  RUN_TEST(test_night_greeting);
  RUN_TEST(test_morning_sentence);
  RUN_TEST(test_snow_thunder_heat_and_english);
  RUN_TEST(test_slippery_joins_the_sentence);
  RUN_TEST(test_slippery_only_when_cold);
  RUN_TEST(test_afternoon_sentence);
  RUN_TEST(test_evening_sentence);
  RUN_TEST(test_day_symbol);
  RUN_TEST(test_symbol_and_sentence_agree);
  RUN_TEST(test_band_picture_by_daylight);
  RUN_TEST(test_event_sentence);
  RUN_TEST(test_event_wordings);
  RUN_TEST(test_wordings_change_every_day);
  RUN_TEST(test_preview_band_switches);
  RUN_TEST(test_picture_follows_the_weather_of_now);
  RUN_TEST(test_band_picture_intensity_hail_wind);
  RUN_TEST(test_wind_sentence);
  RUN_TEST(test_preview_bands_wind);
  RUN_TEST(test_sentence_parts);
  RUN_TEST(test_sentence_lengths);
  RUN_TEST(test_part_forms);
  RUN_TEST(test_cancellations);
  RUN_TEST(test_cancellation_line_names);
  RUN_TEST(test_failed_updates);
  RUN_TEST(test_band_part_of_any_source);
  RUN_TEST(test_evening_start_by_sunset);
  RUN_TEST(test_evening_after_sunset);
  RUN_TEST(test_no_evening_twice);
  RUN_TEST(test_tomorrow_like_today);
  RUN_TEST(test_tomorrow_follows_the_daily_code);
  RUN_TEST(test_chart_geometry);
  RUN_TEST(test_chart_now);
  RUN_TEST(test_chart_symbols);
  RUN_TEST(test_day_parts);
  RUN_TEST(test_chart_curve_is_smoothed);
  RUN_TEST(test_preview_weather_extremes);
  RUN_TEST(test_preview_calendar_columns);
  RUN_TEST(test_preview_calendar_several_days);
  RUN_TEST(test_preview_calendar_emoji);
  RUN_TEST(test_preview_emoji_icons);
  RUN_TEST(test_preview_calendar_settings);
  RUN_TEST(test_calendar_more_hint);
  RUN_TEST(test_calendar_week_line_below_two_wrapped_days);
  RUN_TEST(test_preview_departure_columns);
  RUN_TEST(test_view_incidents_switch);
  RUN_TEST(test_incident_label);
  RUN_TEST(test_notice_prefix);
  RUN_TEST(test_preview_departure_incidents);
  RUN_TEST(test_incident_variants);
  RUN_TEST(test_incident_text_is_cut_at_the_letter);
  RUN_TEST(test_incidents_only_of_drawn_departures);
  RUN_TEST(test_incident_text_two_lines_with_two_departures_each);
  RUN_TEST(test_preview_start_screen);
  RUN_TEST(test_start_screen_version_stays);
  RUN_TEST(test_preview_system_page);
  RUN_TEST(test_wifi_failed_text);
  RUN_TEST(test_system_page_longest_texts_fit);
  RUN_TEST(test_preview_bands);
  RUN_TEST(test_preview_band_lengths);
  RUN_TEST(test_preview_band_topics);
  RUN_TEST(test_traffic_texts);
  RUN_TEST(test_preview_band_traffic);
  return UNITY_END();
}
