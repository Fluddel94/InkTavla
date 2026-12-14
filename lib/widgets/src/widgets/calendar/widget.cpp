#include "widgets/calendar/widget.h"

#include <utility>

#include "core/syslog.h"
#include "core/time.h"
#include "ui/fonts.h"
#include "ui/text.h"
#include "widgets/briefing/sentence.h"
#include "widgets/calendar/column_view.h"
#include "widgets/calendar/datetime.h"
#include "widgets/calendar/texts.h"
#include "widgets/calendar/timezone.h"

namespace widgets::calendar {

using briefing::chooseIndex;
using briefing::Greeting;
using briefing::pick;

namespace {

// Width the title keeps in the shorter form of the event.
constexpr int kEventTitleShortWidth = 260;

// Ends with a full stop, "!", "?" or the "…" of a shortened title.
bool endsSentence(const std::string& text) {
  const std::string ellipsis = "…";
  if (text.size() >= ellipsis.size() &&
      text.compare(text.size() - ellipsis.size(), ellipsis.size(), ellipsis) == 0) {
    return true;
  }
  return !text.empty() && (text.back() == '.' || text.back() == '!' || text.back() == '?');
}

// Wordings of the event, chosen like the weather sentence;
// without the full stop (added unless the title ends a sentence). A no-break
// space joins "um"/"at" and the time.
const std::vector<briefing::Text>& eventWordings(bool timed, bool tomorrow) {
  static const std::vector<briefing::Text> today_timed = {
      {"Um\u00a0{time} {title}", "{title} at\u00a0{time}"},
      {"Heute um\u00a0{time}: {title}", "Next up at\u00a0{time}: {title}"},
      {"Als Nächstes um\u00a0{time}: {title}", "Coming up at\u00a0{time}: {title}"}};
  static const std::vector<briefing::Text> tomorrow_timed = {
      {"Morgen um\u00a0{time} {title}", "Tomorrow at\u00a0{time}: {title}"},
      {"Morgen als Erstes um\u00a0{time}: {title}", "{title} tomorrow at\u00a0{time}"},
      {"Für morgen vorgemerkt: {time} {title}", "First thing tomorrow, {time}: {title}"}};
  static const std::vector<briefing::Text> today_all_day = {
      {"Heute: {title}", "Today: {title}"},
      {"Heute ganztägig: {title}", "All day today: {title}"},
      {"Den ganzen Tag: {title}", "On the calendar today: {title}"}};
  static const std::vector<briefing::Text> tomorrow_all_day = {
      {"Morgen: {title}", "Tomorrow: {title}"},
      {"Morgen ganztägig: {title}", "All day tomorrow: {title}"},
      {"Morgen den ganzen Tag: {title}", "Coming up tomorrow: {title}"}};
  if (timed) return tomorrow ? tomorrow_timed : today_timed;
  return tomorrow ? tomorrow_all_day : today_all_day;
}

}  // namespace

Part bandPart(const Occurrences& occurrences, const DisplayConfig& display,
              const BandContext& context) {
  Part part;
  part.rank = 40;
  part.cut = true;
  const int64_t now_s = context.now_s;
  const bool tomorrow = context.tomorrow;
  DisplayConfig d = display;
  d.days = 2;
  d.past = false;
  const std::vector<AgendaDay> agenda = buildAgenda(occurrences, now_s, context.language, d);
  const size_t index = tomorrow ? 1 : 0;
  if (agenda.size() <= index) return part;
  const Entry* timed = nullptr;
  const Entry* all_day = nullptr;
  for (const Entry& e : agenda[index].entries) {
    if (e.kind == Entry::Kind::kTimed && timed == nullptr && (tomorrow || e.next)) {
      timed = &e;
    }
    if (e.kind == Entry::Kind::kAllDay && !e.continues && all_day == nullptr) {
      all_day = &e;
    }
  }
  const Entry* e = timed != nullptr ? timed : all_day;
  // The next timed event of the same day after it (for the longer form).
  const Entry* second = nullptr;
  if (e != nullptr && e == timed) {
    bool after = false;
    for (const Entry& x : agenda[index].entries) {
      if (&x == e) {
        after = true;
      } else if (after && x.kind == Entry::Kind::kTimed && !x.past && !x.title.empty()) {
        second = &x;
        break;
      }
    }
  }
  if (e == nullptr || e->title.empty()) return part;
  const bool with_time = e->kind == Entry::Kind::kTimed;
  const std::vector<briefing::Text>& list = eventWordings(with_time, tomorrow);
  core::LocalTime t;
  core::toLocalTime(now_s, t);
  const Greeting greeting =
      tomorrow ? Greeting::kEvening
               : (t.hour < briefing::kMorningEndHour ? Greeting::kMorning : Greeting::kDay);
  const char* wording = pick(list[chooseIndex(list.size(), now_s, greeting)], context.language);
  const auto fillIn = [&](const char* pattern, const std::string& title) {
    std::string out = pattern;
    size_t pos;
    if ((pos = out.find("{time}")) != std::string::npos) out.replace(pos, 6, e->time);
    if ((pos = out.find("{title}")) != std::string::npos) out.replace(pos, 7, title);
    return out;
  };
  const auto finish = [](std::string out) {
    if (!endsSentence(out)) out += ".";
    return out;
  };
  part.text = finish(fillIn(wording, e->title));
  const bool de = context.language == ui::Language::kGerman;
  // "09:30 Zahnarzt.", "Morgen 08:00 Zahnarzt.", "Heute: Geburtstag Oma."
  const std::string cut =
      ui::fitTextEllipsis(ui::fonts::kFraunces38, e->title, kEventTitleShortWidth);
  const char* pattern = with_time
                            ? (tomorrow ? (de ? "Morgen {time} {title}" : "Tomorrow {time} {title}")
                                        : "{time} {title}")
                            : (tomorrow ? (de ? "Morgen: {title}" : "Tomorrow: {title}")
                                        : (de ? "Heute: {title}" : "Today: {title}"));
  const std::string s = finish(fillIn(pattern, e->title));
  if (s != part.text) part.shorter = s;
  if (cut != e->title) part.shortest = finish(fillIn(pattern, cut));
  if (second != nullptr && !endsSentence(e->title)) {
    // "Um 09:30 Zahnarzt, danach um 14:00 Elternabend."
    std::string more = de ? ", danach um\u00a0" + second->time + " " + second->title
                          : ", then " + second->title + " at\u00a0" + second->time;
    part.longer = finish(fillIn(wording, e->title) + more);
  }
  return part;
}

Part CalendarSource::bandPart(const BandContext& context) const {
  return calendar::bandPart(occurrences_, config_.display, context);
}

BandName CalendarSource::bandName(ui::Language language) const {
  if (language == ui::Language::kGerman) {
    return {"Der Kalender lässt sich gerade nicht abrufen",
            "Der Kalender lässt sich nicht abrufen – bitte die Adresse prüfen", "Kalender"};
  }
  return {"The calendar cannot be loaded right now",
          "The calendar cannot be loaded – please check its address", "calendar"};
}

CalendarSource::CalendarSource(Source& api, Config config)
    : api_(api), config_(std::move(config)) {}

SetupMessage CalendarSource::setupMessage(ui::Language language) const {
  return {label(language, Label::kAddressMissing),
          ui::text(language, ui::Text::kSetUpOnSettingsPage)};
}

FetchError errorForStatus(int status) {
  switch (status) {
    case 400:
    case 401:
    case 403:
    case 404:
    case 410:
      return FetchError::kAddress;
    default:
      return FetchError::kNetwork;
  }
}

Problem CalendarSource::problem(ui::Language language) const {
  switch (error_) {
    case FetchError::kAddress:
      return {label(language, Label::kCheckAddress),
              ui::text(language, ui::Text::kCheckOnSettingsPage), true};
    case FetchError::kNetwork:
    case FetchError::kTimeout:
      return {label(language, Label::kUnreachable), "", false};
    case FetchError::kNone:
      break;
  }
  return {};
}

bool CalendarSource::fetch(int64_t wall_s) {
  if (!core::isValidUnixTime(wall_s)) return false;
  const int64_t today = localDay(wall_s);
  const int64_t last_day = today + config_.display.days - 1 + kExtraDays;
  Parser parser(deviceToUtc(today * kSecondsPerDay), deviceToUtc((last_day + 1) * kSecondsPerDay));
  const bool fetched = api_.fetchCalendar(parser);
  if (fetched) parser.finish();
  if (parser.notCalendar()) {
    error_ = FetchError::kAddress;
    return false;
  }
  if (!fetched) {
    error_ = api_.lastError();
    return false;
  }
  if (!parser.valid()) {
    // Started as iCal but ended early (connection cut off).
    error_ = FetchError::kNetwork;
    return false;
  }
  error_ = FetchError::kNone;
  bool cut = false;
  occurrences_ = expandEvents(parser, today, last_day, &cut);
  // A limit leaves events out: a warning in the system log, only numbers,
  // never titles. Once, not with every update.
  const bool reached = parser.truncated() || cut;
  if (reached && !limit_reached_) {
    core::logWarning("calendar", "limit reached: %u of %u events kept, at most %u entries",
                     static_cast<unsigned>(parser.events().size()),
                     static_cast<unsigned>(parser.eventsRead()),
                     static_cast<unsigned>(kMaxOccurrences));
  }
  limit_reached_ = reached;
  // Broken entries and undescribed time zones: noted the same way.
  const size_t unreadable = parser.unreadable();
  if (unreadable > 0 && !unreadable_noted_) {
    core::logWarning("calendar", "%u entries not readable (skipped or incomplete)",
                     static_cast<unsigned>(unreadable));
  }
  unreadable_noted_ = unreadable > 0;
  const size_t zones = parser.unknownZones();
  if (zones > 0 && !unknown_zone_noted_) {
    core::logWarning("calendar", "%u time zones without description: device time used",
                     static_cast<unsigned>(zones));
  }
  unknown_zone_noted_ = zones > 0;
  return true;
}

std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues) {
  Config config = parseConfig(section, issues);
  if (api == nullptr) return nullptr;
  return std::make_unique<CalendarSource>(*api, std::move(config));
}

std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step) {
  return std::make_unique<AgendaColumnView>(static_cast<const CalendarSource&>(source), step);
}

}  // namespace widgets::calendar
