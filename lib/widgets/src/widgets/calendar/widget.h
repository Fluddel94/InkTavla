#pragma once

// The calendar widget: a data source that reads the private iCal address of
// a calendar (Google Calendar, Outlook, Nextcloud, iCloud) every 15 minutes
// (setting refresh_minutes)
// and a view that shows an agenda of today, tomorrow and the rest of the
// week.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "ui/layout.h"
#include "widgets/calendar/agenda.h"
#include "widgets/calendar/config.h"
#include "widgets/calendar/parser.h"
#include "widgets/widget.h"

namespace widgets::calendar {

// Why a request for the calendar failed.
enum class FetchError : uint8_t {
  kNone,
  kNetwork,  // no connection, timeout, server error: tried again
  kAddress,  // the address is wrong: rejected (401/403/404/410) or no iCal file
  kTimeout,  // stopped after a time limit (api.h, address_test.h)
};

// Kind of error for the HTTP status of a failed request (negative: error
// of the HTTP client).
FetchError errorForStatus(int status);

// Where the calendar comes from: the iCal address on the device, saved files
// in tests.
class Source {
 public:
  virtual ~Source() = default;
  // True if an address is set.
  virtual bool configured() const = 0;
  // Feeds the whole iCal file into parser as it arrives (without
  // finish()). False if the request failed.
  virtual bool fetchCalendar(Parser& parser) = 0;
  // Why the last fetchCalendar() failed (before the parser saw anything
  // wrong with the file).
  virtual FetchError lastError() const { return FetchError::kNetwork; }
};

// Days read beyond the agenda, so that after midnight the next days are
// still there if a request fails.
inline constexpr int kExtraDays = 2;

// The part of the band's sentence (rank 40; 2026-11-16): before the evening
// (BandContext::tomorrow) the next event of today that has not begun yet
// ("Um 09:30 Zahnarzt."), or, if no timed event is left, an all-day event
// that begins today ("Heute: Geburtstag Oma."); in the evening the first
// event of tomorrow ("Morgen um 08:00 Zahnarzt.", "Morgen: Geburtstag
// Oma."). Events that began on an earlier day are not named again. The
// settings of the column apply (all-day events, words left out). Shorter
// "09:30 Zahnarzt." ("Morgen 08:00 …", "Heute: …"), shortest the same with a
// long title cut with "…" (Part::cut), longer with the next timed event of
// the same day ("…, danach um 14:00 Elternabend.", 2026-11-24). Three
// wordings for each case, chosen like those of the weather; English
// with the title first ("Kino mit Lena at 18:30.").
Part bandPart(const Occurrences& occurrences, const DisplayConfig& display,
              const BandContext& context);

// Data source: the occurrences of the coming days.
class CalendarSource : public DataSource {
 public:
  // api must outlive the source.
  explicit CalendarSource(Source& api, Config config = {});

  const char* id() const override { return "calendar"; }
  SetupMessage setupMessage(ui::Language language) const override;

  bool fetches() const override { return true; }
  // Every refresh_minutes (default 15) at a second between 2 and 15 (chosen
  // at random at each start): after the minute is drawn and before the
  // departures (seconds 20-45). Retries from 1 minute on, doubling.
  core::Schedule schedule() const override {
    return {static_cast<uint32_t>(config_.calendar.refresh_minutes) * 60, 2, 60, 13};
  }
  bool isSetUp() const override { return api_.configured(); }
  // Needs the time (the window starts today); false before NTP has answered.
  bool fetch(int64_t wall_s) override;
  // "Kalender-Adresse prüfen" or "Kalender nicht erreichbar" after a failed
  // update.
  Problem problem(ui::Language language) const override;
  Part bandPart(const BandContext& context) const override;
  BandName bandName(ui::Language language) const override;
  FetchError lastError() const { return error_; }

  // Occurrences of today and the following days - 1 + kExtraDays days (as of
  // the last successful update).
  const Occurrences& occurrences() const { return occurrences_; }
  const Config& config() const { return config_; }

 private:
  Source& api_;
  Config config_;
  Occurrences occurrences_;
  FetchError error_ = FetchError::kNone;
  bool limit_reached_ = false;       // logged once when a limit is first reached
  bool unreadable_noted_ = false;    // the same for unreadable entries
  bool unknown_zone_noted_ = false;  // and for undescribed time zones
};

// For the list of widgets (generated_widgets.cpp, from widget.json): reads
// the widget's section of the configuration (reporting problems) and makes
// the source, nullptr without an API; makes a view of that source.
std::unique_ptr<DataSource> createSource(JsonObjectConst section, Source* api,
                                         core::ConfigIssues& issues);
std::unique_ptr<View> createView(const DataSource& source, ui::SizeStep step);

}  // namespace widgets::calendar
