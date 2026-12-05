#pragma once

// The sentence at the top of the "Briefing" layout, built from fixed rules
// and text blocks (no AI): a greeting by the time of day, then (2026-10-28)
//  1. no Wi-Fi ("Keine Verbindung zum WLAN – die Angaben sind von 07:12.",
//     shorter "Kein WLAN – Stand 07:12."), or, with Wi-Fi, widgets whose
//     updates fail ("Die Abfahrten lassen sich gerade nicht abrufen – Stand
//     07:12.", shorter without the time)
//  2. a cancelled departure among the next kCancellationDepartures of each
//     section (direction, station) within the next hour, at most one ("Die
//     S2 um 07:54 nach Dachau fällt aus.")
//  3. always a sentence about the weather, by the time of day:
//     - before kMorningEndHour the whole day ("Heute wird es sonnig, bis
//       16°."),
//     - then the afternoon and the evening ("Ab 16 Uhr regnet es – Schirm
//       mit. Am Abend 9°."); after sunset the evening ("Ein klarer,
//       trockener Abend, später 5°."),
//     - from eveningStartHour() tomorrow ("Morgen früh Nebel, später
//       sonnig, bis 12°.").
//  3a. a traffic jam on TomTom's route of the drive time widget (R4,
//     2026-12-05; see trafficText()), ranked after a cancellation,
//  4. the next event of the calendar (2026-11-16, see eventText()): of
//     today until eveningStartHour(), then the first one of tomorrow.
// The parts stand side by side; the rank decides their order and which part
// gets shorter first or gives way when the sentence does not fit.
// Lengths (2026-11-24, 1a): every widget gives its part in up to three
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
#include "widgets/calendar/agenda.h"
#include "widgets/mvg/departure.h"
#include "widgets/route/trip.h"
#include "widgets/weather/forecast.h"

namespace widgets::briefing {

inline constexpr int kMaybeRainPercent = 30;
inline constexpr int kRainPercent = 70;
// Wind (W1, 2026-11-22): a sentence from weather::kWindyGustKmh ("Dazu windig
// mit kräftigen Böen.", only in the full form), from kStormGustKmh
// ("Stürmisch, Sturmböen möglich.", "– Kapuze statt Schirm." instead of
// "– Schirm mit.") and from kHurricaneGustKmh ("Achtung, orkanartige
// Böen."); gusts of the hours ahead today, in the evening of tomorrow from
// kWindFirstHour to kWindLastHour. No speeds (Tobias).
inline constexpr int kWindFirstHour = 6;
inline constexpr int kWindLastHour = 22;
inline constexpr int kHotDegrees = 30;
// Difference of tomorrow's high to today's that is mentioned in the evening.
inline constexpr int kTemperatureJumpDegrees = 8;
// Cancellations: only among the next departures, up to this long ahead.
inline constexpr int kCancellationDepartures = 2;
inline constexpr int64_t kCancellationAheadS = 3600;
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
// Snow, or rain at or below this temperature: "Es kann glatt werden."
inline constexpr int kSlipperyDegrees = 1;

// kNight is only a greeting, never a period of the weather sentence (F1).
enum class Greeting { kMorning, kDay, kEvening, kNight };

// The greeting (F1, 2026-11-29): before kNightEndHour night, before 11 h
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
// cloud for rain that is only possible. Since W1 with intensity and hail,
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
std::string windText(int gust, bool tomorrow, ui::Language language);

// "8°" (temperature of now) below the picture.
std::string nowText(const WeatherSummary& summary, ui::Language language);

// The weather sentence for the time of day of now_s (see above); "" without
// values for the day it is about. *shorter (if given) gets a shorter form
// without the temperature, for when the whole sentence does not fit.
// *longer (if given) gets a longer form with a look at the next time of day
// (2026-11-24): in the morning "Am Abend noch 9°.", in the afternoon the
// sentence of tomorrow, in the evening "Heute Nacht bis 2°."; "" if there
// is nothing to add.
std::string weatherSentence(const weather::Forecast& forecast, int64_t now_s, ui::Language language,
                            std::string* shorter = nullptr, std::string* longer = nullptr);

// "Keine Verbindung zum WLAN – die Angaben sind von 07:12." (as_of = "" if
// unknown).
std::string offlineText(const std::string& as_of, ui::Language language);

// Widgets of the screen that the band can name when their updates fail.
enum class Source { kWeather, kDepartures, kCalendar };

struct FailedSource {
  Source source;
  std::string as_of;      // time of its last data ("" if it never had any)
  bool settings = false;  // a setting is wrong (e.g. the calendar address)
};

// "Das Wetter lässt sich gerade nicht abrufen – Stand 07:12." for one
// source, "Wetter und Abfahrten lassen sich gerade nicht abrufen." for
// several; "" for none.
std::string failureText(const std::vector<FailedSource>& failed, ui::Language language);

// "Die S2 um 07:54 nach Dachau fällt aus." if one of the next
// kCancellationDepartures departures of a section (from now on; each
// direction or station for itself, these are always among the rows the
// column draws) is cancelled and leaves within kCancellationAheadS; the
// earliest such one. "" if none. *shorter (if given) gets "S2 um 07:54
// fällt aus.", *longer (if given) adds the next departure of the same line
// to the same destination ("…, die nächste fährt um 08:14."), "" if there is
// none (2026-11-24).
std::string cancellationText(const std::vector<mvg::Section>& sections, int64_t now_s,
                             ui::Language language, std::string* shorter = nullptr,
                             std::string* longer = nullptr);

// The event of the sentence (2026-11-16): before the evening (see
// weatherPeriod()) the next event of today that has not begun yet ("Um
// 09:30 Zahnarzt."), or, if no timed event is left, an all-day event that
// begins today ("Heute: Geburtstag Oma."); in the evening the first event
// of tomorrow ("Morgen um 08:00 Zahnarzt.", "Morgen: Geburtstag Oma.").
// Events that began on an earlier day are not named again. The settings of
// the column apply (all-day events, words left out). "" for none. *shorter
// (if given) gets the short form "09:30 Zahnarzt." ("Morgen 08:00 …",
// "Heute: …"), *shortest (if given) the same with a long title shortened
// with "…" ("" if it fits), *longer (if given) adds the next
// timed event of the same day ("…, danach um 14:00 Elternabend."), "" if
// there is none (2026-11-24).
// Three wordings for each case (2026-11-16, V1), chosen like those of the
// weather by the date and the time of day; English with the title first
// ("Kino mit Lena at 18:30.").
std::string eventText(const calendar::Occurrences& occurrences,
                      const calendar::DisplayConfig& display, int64_t now_s, bool tomorrow,
                      ui::Language language, std::string* shorter = nullptr,
                      std::string* longer = nullptr, std::string* shortest = nullptr);

// Traffic of the drive time widget (R4, 2026-12-05): said from this delay
// of TomTom's route (trafficDelayInSeconds, all its jams together) or when
// TomTom reports a closure on it. No sentence about faster alternatives:
// TomTom already picks the fastest route with the traffic of now (in the
// test week an alternative was at most 1.8 min faster).
inline constexpr int kTrafficMinDelayS = 300;

// The jam of TomTom's route (trip.routes[0]): "9 Minuten Stau auf der A99."
// (one road; on several "9 Minuten Stau, vor allem auf der A99." with the
// road of the largest jam; without a road that fits the sentence "9 Minuten
// Stau unterwegs."), *shorter (if given) "9 min Stau auf der A99.", the
// shorter ones "A99: +9 min Stau." and "+9 min Stau.". A closure on the
// route: "Sperrung auf der A99, 9 Minuten Stau." (the jam only from
// kTrafficMinDelayS), "Sperrung auf der A99.", "A99 gesperrt.",
// "Sperrung.". "" below kTrafficMinDelayS and without closure. English
// "A 9-minute delay on the A99." ... "+9 min delay.", "Road closed on the
// A99." ... "Road closed.". *text is the usual form; *longer, *shorter and
// *shortest are filled in the order longer, text, shorter, shortest.
std::string trafficText(const route::Trip& trip, ui::Language language,
                        std::string* shorter = nullptr, std::string* longer = nullptr,
                        std::string* shortest = nullptr);

// --- The whole sentence -----------------------------------------------------

// Topics of the parts; the order is the rank and the reading order.
enum class Topic {
  kOffline,
  kFailure,
  kCancellation,
  kTraffic,  // same rank as a cancellation, after it (R4)
  kWeather,
  kEvent,
};

struct Part {
  Topic topic;
  std::string text;
  std::string shorter;   // shorter form, "" = none
  std::string longer;    // longer form, "" = none (2026-11-24)
  std::string shortest;  // after the shorter one (the event with its title cut), "" = none
};

// The forms of a part from the longest to the shortest (at least one):
// longer, text, shorter, shortest, each only if it differs.
std::vector<std::string> partForms(const Part& part);

// The greeting when the sentence has nothing else to say (2026-11-24):
// "Guten Morgen und einen schönen Dienstag." (weekday 0 = Sunday). At night
// without the weekday (F1): "Ruhige Nacht.".
std::string greetingAlone(Greeting greeting, int weekday, ui::Language language);

// What the sentence is built from; nullptr for a source without fresh data.
struct SentenceInput {
  int64_t now_s = 0;
  ui::Language language = ui::Language::kGerman;
  bool online = true;
  std::string as_of;  // time of the last weather data for the offline part
  // Widgets whose updates have failed for a while (only said when online).
  std::vector<FailedSource> failed;
  const weather::Forecast* forecast = nullptr;
  const std::vector<mvg::Section>* departures = nullptr;
  // Occurrences of the calendar with the settings of its column.
  const calendar::Occurrences* events = nullptr;
  calendar::DisplayConfig event_display;
  // The routes of the drive time widget, only fresh and in its time window
  // (R4).
  const route::Trip* trip = nullptr;
};

// The parts that apply, ordered by rank.
std::vector<Part> sentenceParts(const SentenceInput& input);

// Greeting and the parts, in order.
std::string joinSentence(const std::string& greeting, const std::vector<Part>& parts);

}  // namespace widgets::briefing
