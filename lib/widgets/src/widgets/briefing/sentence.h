#pragma once

// The sentence at the top of the "Briefing" layout, built from fixed rules
// and text blocks (no AI): a greeting by the time of day, then (2026-10-28)
//  1. no Wi-Fi ("Keine Verbindung zum WLAN – die Angaben sind von 07:12.",
//     shorter "Kein WLAN – Stand 07:12."), or, with Wi-Fi, widgets whose
//     updates fail ("Die Abfahrten lassen sich gerade nicht abrufen – Stand
//     07:12.", shorter without the time)
//  2. the parts of the widgets on the screen (see
//     widgets::Part and DataSource::bandPart()), ordered by their rank.
//     The weather sentence (below) is the weather widget's part:
//     - before kMorningEndHour the whole day ("Heute wird es sonnig, bis
//       16°."),
//     - then the afternoon and the evening ("Ab 16 Uhr regnet es – Schirm
//       mit. Am Abend 9°."; from 18 h, when the greeting is "Guten Abend"
//       already, "Später 9°."); after sunset the evening ("Ein klarer,
//       trockener Abend, später 5°."),
//     - from eveningStartHour() tomorrow ("Morgen früh Nebel, später
//       sonnig, bis 12°."); from the same hour the event is of tomorrow
//       (BandContext::tomorrow).
// The parts stand side by side; the rank decides their order and which part
// gets shorter first or gives way when the sentence does not fit
// (weather 10, cancellation 20, jam 30, event 40).
// Lengths (2026-11-24): every widget gives its part in up to three
// forms, longer, the usual one and shorter; the band picks them so that the
// sentence fills at least half and at most about 85 % of its three lines (see
// layoutParts()). Only one widget with something to say tells more, several
// get shorter. Disruption messages are in
// their column, not in the sentence. Sources without fresh data
// leave their parts out.
//
// Sentence and symbols never contradict each other (2026-10-28):
// - today: the sky words come from the same weather as the band picture
//   (bandCondition()), rain from the same rule (rainAhead()): "Schirm mit"
//   exactly when the picture is the umbrella (a probability of kRainPercent
//   or more in one of the hours ahead), "vielleicht" from kMaybeRainPercent
//   or when the picture would be rain by the amounts;
// - tomorrow: the weather word comes from the daily code of Open-Meteo, as
//   the symbol of the weather column; the hours give the times ("ab 10 Uhr").
//   "Schirm einpacken" only if the daily code is wet; weather of the code
//   that the daylight hours do not show is "zeitweise".
// Of several wordings for the same weather the date and the time of day pick
// one, so it stays the same until the next change of the time of day.

#include <cstdint>
#include <string>
#include <vector>

#include "ui/i18n.h"
#include "ui/icons.h"
#include "widgets/weather/forecast.h"
#include "widgets/widget.h"

namespace widgets::briefing {

inline constexpr int kMaybeRainPercent = 30;
inline constexpr int kRainPercent = 70;
// Wind: a sentence from weather::kWindyGustKmh ("Dazu windig
// mit kräftigen Böen.", only in the full form), from kStormGustKmh
// ("Stürmisch, Sturmböen möglich.", "– Kapuze statt Schirm." instead of
// "– Schirm mit.") and from kHurricaneGustKmh ("Achtung, orkanartige
// Böen."); gusts of the hours ahead today, in the evening of tomorrow from
// kWindFirstHour to kWindLastHour. No speeds (design decision).
inline constexpr int kWindFirstHour = 6;
inline constexpr int kWindLastHour = 22;
inline constexpr int kHotDegrees = 30;
// Difference of tomorrow's high to today's that is mentioned in the evening.
inline constexpr int kTemperatureJumpDegrees = 8;
// "Am Abend 9°": the temperature at this hour (or the next hour, if later).
inline constexpr int kEveningHour = 20;
// Times of day of the weather sentence: the whole day before this hour.
inline constexpr int kMorningEndHour = 11;
// Tomorrow from the first full hour after sunset (the first hour of today
// that Open-Meteo marks as night), but never before or after these hours
// (2026-10-28). Without hours of today: kEveningEarliestHour in winter time,
// kEveningSummerHour in summer time.
inline constexpr int kEveningEarliestHour = 18;
inline constexpr int kEveningLatestHour = 21;
inline constexpr int kEveningSummerHour = 19;
// "Es kann glatt werden.": when it is likely wet and a wet
// hour of the span (today from now to 23 h, tomorrow 6-22 h) is at or below
// this temperature, whatever falls (rain, sleet, snow, thunder).
inline constexpr int kSlipperyDegrees = 1;

// kNight is only a greeting, never a period of the weather sentence.
enum class Greeting { kMorning, kDay, kEvening, kNight };

// The greeting: before kNightEndHour night, before 11 h
// morning, before 18 h day, then evening up to 23:59 (the greeting only; the
// weather sentence follows weatherPeriod()).
inline constexpr int kNightEndHour = 4;
Greeting greetingFor(int hour);

// Hour from which the weather sentence is about tomorrow (see above).
int eveningStartHour(const weather::Forecast& forecast, int64_t now_s);

// Time of day of the weather sentence: kMorning before kMorningEndHour,
// kEvening from eveningStartHour(), else kDay.
Greeting weatherPeriod(const weather::Forecast& forecast, int64_t now_s);

const char* greetingText(Greeting greeting, ui::Language language);

// What the picture of the band shows: by daylight the weather of the rest
// of the daylight hours, at night the weather of now; the umbrella
// (snowflake, thunderstorm) for likely rain in the hours ahead today, a
// cloud for rain that is only possible. With intensity and hail,
// and from gusts of weather::kStormGustKmh the wind pictures (see
// summarize()).
struct WeatherSummary {
  bool valid = false;  // today's values are in the forecast
  int current = 0;     // temperature now (rounded)
  ui::WeatherIcon picture = ui::WeatherIcon::kSun;
};

// Today's weather from the forecast as of now_s (local time of the device).
WeatherSummary summarize(const weather::Forecast& forecast, int64_t now_s);

// The wind sentence for gusts in km/h ("" below weather::kWindyGustKmh).
// For tomorrow without "Morgen": it follows the sentence of tomorrow, which
// says it already.
std::string windText(int gust, bool tomorrow, ui::Language language);

// "8°" (temperature of now) below the picture.
std::string nowText(const WeatherSummary& summary, ui::Language language);

// The weather sentence for the time of day of now_s (see above); "" without
// values for the day it is about. *shorter (if given) gets a shorter form
// without the temperature, for when the whole sentence does not fit.
// *longer (if given) gets a longer form with a look at the next time of day
// (2026-11-24): in the morning "Am Abend noch 9°.", in the afternoon the
// sentence of tomorrow ("Morgen ebenso, bis 8°." if it would say the same
// weather as today's), in the evening "Heute Nacht bis 2°."; "" if there
// is nothing to add. *shortest (if given) gets a form that is shorter
// still, only where the shorter form is long ("Morgen früh Regen, ab 19 Uhr
// Schnee – es kann glatt werden."); else "".
std::string weatherSentence(const weather::Forecast& forecast, int64_t now_s, ui::Language language,
                            std::string* shorter = nullptr, std::string* longer = nullptr,
                            std::string* shortest = nullptr);

// The weather sentence as the weather widget's part (rank 10: first and
// left out last).
Part weatherPart(const weather::Forecast& forecast, const BandContext& context);

// "Keine Verbindung zum WLAN – die Angaben sind von 07:12." (as_of = "" if
// unknown).
std::string offlineText(const std::string& as_of, ui::Language language);

// A widget of the screen whose updates fail (see DataSource::bandName()).
struct FailedSource {
  BandName name;
  std::string as_of;      // time of its last data ("" if it never had any)
  bool settings = false;  // a setting is wrong (e.g. the calendar address)
};

// "Das Wetter lässt sich gerade nicht abrufen – Stand 07:12." for one
// source, "Wetter und Abfahrten lassen sich gerade nicht abrufen." for
// several; "" for none.
std::string failureText(const std::vector<FailedSource>& failed, ui::Language language);

// --- The whole sentence -----------------------------------------------------

// The forms of a part from the longest to the shortest (at least one):
// longer, text, shorter, shortest, each only if it differs.
std::vector<std::string> partForms(const Part& part);

// The greeting when the sentence has nothing else to say (2026-11-24):
// "Guten Morgen und einen schönen Dienstag.", "Noch einen schönen Dienstag.",
// "Einen schönen Dienstagabend." – without "Tag" or "Abend" twice (weekday 0 =
// Sunday). At night without the weekday: "Ruhige Nacht.".
std::string greetingAlone(Greeting greeting, int weekday, ui::Language language);

// Wordings in both languages; the date and the time of day choose one of
// `count` (the next one every day), so it stays the same until the next
// change of the time of day. Also used by the parts of the widgets.
struct Text {
  const char* de;
  const char* en;
};
const char* pick(const Text& text, ui::Language language);
size_t chooseIndex(size_t count, int64_t now_s, Greeting greeting);

// Greeting and the parts, in order.
std::string joinSentence(const std::string& greeting, const std::vector<Part>& parts);

}  // namespace widgets::briefing
