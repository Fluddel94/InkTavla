#pragma once

// Display controller: the main loop of the device.
//
// It decides *when* data is fetched (scheduler), keeps track of how fresh
// the data of every slot is, has the screen drawn and decides between no,
// partial and full refresh. It is the only part that talks to the panel.
//
// What is drawn and where is decided above core: widgets implement Content
// (fetching) and a ScreenRenderer composes the whole frame from the state
// passed in. Time comes from a Clock, so the whole loop runs on the PC with a
// simulated clock, simulated network and a PNG display (see hal::PngDisplay).

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "core/access_notice.h"
#include "core/freshness.h"
#include "core/refresh.h"
#include "core/scheduler.h"
#include "core/syslog.h"
#include "core/system_report.h"
#include "hal/display.h"

namespace core {

class Clock {
 public:
  virtual ~Clock() = default;
  virtual int64_t monotonicMs() const = 0;  // milliseconds since start, never goes back
  virtual int64_t wallTime() const = 0;     // Unix seconds, invalid before NTP
  // A random number for spreading fetches (Schedule::spread_s); 0 means no
  // spread (default, tests).
  virtual uint32_t randomNumber() const { return 0; }
};

// Clock of the device (or the PC): monotonicMs() and the system time.
class SystemClock : public Clock {
 public:
  int64_t monotonicMs() const override;
  int64_t wallTime() const override;
  uint32_t randomNumber() const override;  // hardware random on the device
};

// Data of one slot as seen by the controller (implemented by the widgets).
class Content {
 public:
  virtual ~Content() = default;

  // False for contents without data of their own (e.g. the header).
  virtual bool fetches() const { return false; }
  virtual Schedule schedule() const { return {}; }

  // False if settings are missing; then nothing is fetched.
  virtual bool isSetUp() const { return true; }

  // Fetches fresh data; true on success. A failure keeps the old data.
  // A failure may note its reason with core::noteFetchProblem() for the
  // system log. Checkpoints in it may draw the screen
  // (core/fetch_checkpoint.h): what is drawn changes only at its end.
  virtual bool fetch(int64_t wall_s) {
    (void)wall_s;
    return true;
  }

  // Whether a successful fetch is drawn at once. False: shown with the next
  // regular redraw (every minute at kRedrawSecond), so a fetch spread over
  // the minute does not refresh the panel a second time; the first data and
  // data after a failure are still drawn at once.
  virtual bool drawsAtOnce() const { return true; }

  // A successful fetch taking at least this long is logged with its
  // duration (it holds up the other sources). A source that
  // is always slow (large answers) sets its own threshold, so the log shows
  // only the unusual cases.
  static constexpr int64_t kDefaultSlowFetchMs = 5000;
  virtual int64_t slowFetchMs() const { return kDefaultSlowFetchMs; }

  // Name in the system log, e.g. "mvg" (fixed text, at most 8 characters).
  virtual const char* logName() const { return "data"; }
};

struct ContentStatus {
  DataState state = DataState::kFresh;
  int64_t last_success_wall_s = 0;  // for the age hint
};

struct ScreenState {
  int64_t wall_s = 0;
  // Network as shown: a lost connection only counts as offline after
  // DisplayController::kOfflineGraceMs, like a failing data source.
  bool network_connected = false;
  std::vector<ContentStatus> contents;  // in the order of addContent()
  // Settings page or Wi-Fi setup hotspot, if open.
  AccessNotice notice;
  // The start screen is shown instead of the content (see
  // DisplayController::enableStartScreen()).
  bool starting = false;
  // The network as it is now, without the grace period (for the start
  // screen: "waiting for Wi-Fi").
  bool network_up = false;
  // The system page is shown instead of everything else (KEY2, see
  // DisplayController::showSystemPage()).
  bool system_page = false;
};

// Composes the frame from the state (implemented above core).
class ScreenRenderer {
 public:
  virtual ~ScreenRenderer() = default;
  virtual FrameView render(const ScreenState& state) = 0;
  // Areas checked for changes, e.g. the header and every slot.
  virtual std::vector<hal::Rect> areas() const = 0;
};

class DisplayController {
 public:
  // Redraw at this second of every minute (clock in the header), aligned
  // with the MVG update so that both change in one refresh.
  static constexpr int32_t kRedrawSecond = 1;
  // A connection lost for less than this is not shown (Wi-Fi symbol,
  // "Keine Verbindung"): short dropouts are bridged like failing updates.
  // The time counts from the loss, or from the start before the first
  // connection.
  static constexpr int64_t kOfflineGraceMs = Freshness::kGraceMs;
  // The start screen ends at the latest this long after the start, or after
  // the first connection if that comes later (kStartAfterConnectMs).
  static constexpr int64_t kStartMaxMs = 20000;
  static constexpr int64_t kStartAfterConnectMs = 15000;
  // The system page closes by itself after this time.
  static constexpr int64_t kSystemPageMs = 2 * 60 * 1000;
  // Fetches of every source are summed up in the log once per period
  // (single fetches are only logged when they fail or work again).
  static constexpr int64_t kLogSummaryMs = 60 * 60 * 1000;
  // A source still failing after this time is logged as an error once.
  static constexpr int64_t kLongFailureMs = 30 * 60 * 1000;
  // Pass interval while the sources wait for the first connection since
  // the start (nothing is fetched before it).
  static constexpr int64_t kNoNetworkPollMs = 1000;

  DisplayController(Clock& clock, hal::Display& display, ScreenRenderer& renderer,
                    int full_refresh_minutes);

  // Adds the content of the next slot (order = order in ScreenState).
  void addContent(Content& content);

  // Shows a start screen (ScreenState::starting) until every content has
  // had a first result: data, or a failed attempt while connected. Without
  // a network it stays (the Wi-Fi notices end it, see setAccessNotice());
  // with a network it ends at the latest after kStartMaxMs or
  // kStartAfterConnectMs after the first connection. The switch to the
  // content is a full refresh. Call before the first step().
  void enableStartScreen();

  // Current state of the network; the screen shows it after the grace
  // period (see kOfflineGraceMs).
  void setNetworkConnected(bool connected);

  // Fetches everything now (e.g. a button press).
  void requestUpdate();

  // The next refresh of the panel is a full one (e.g. a button press
  // against ghosting); redraws at once.
  void requestFullRefresh();

  // Shows or hides the notice of the settings page or the Wi-Fi setup;
  // redraws at once when it changes, before due fetches (like
  // showSystemPage()). A Wi-Fi notice ends the start screen.
  void setAccessNotice(const AccessNotice& notice);

  // Shows the system page instead of everything else, or the normal screen
  // again (full refresh both ways). It closes by itself after
  // kSystemPageMs; while shown it is redrawn every minute. The next step()
  // draws it before it runs due fetches, so a button is answered first.
  void showSystemPage(bool show);
  bool systemPageShown() const { return system_page_; }

  // Called once per kLogSummaryMs after the summary of the sources (e.g. to
  // log the memory on the device).
  void setSummaryHook(std::function<void()> hook) { summary_hook_ = std::move(hook); }

  // Asked before every fetch of a pass: true ends the pass, so the main
  // loop handles a button first (KEY1 waiting for the running fetch, or a
  // press after the last checkpoint); the rest stays due.
  void setButtonWaiting(std::function<bool()> waiting) { button_waiting_ = std::move(waiting); }

  // The checkpoint of a running fetch (core/fetch_checkpoint.h): draws a
  // page or notice changed by a button and the due minute, as a partial
  // refresh (the periodic full refresh waits for the end of the pass), not if
  // a redraw was wanted before the fetch (KEY1: once, at the end). The
  // fetching source still shows its old data. Nothing else runs: no fetch,
  // no log summary. Outside a fetch of step() it does nothing. Returns the
  // milliseconds it took.
  uint32_t checkpoint();

  // Every fetching source with its fetch statistics, in the order of
  // addContent().
  std::vector<SourceReport> sourceReports() const;

  // One pass of the main loop: draws a changed page or notice first, runs
  // due fetches, redraws and refreshes the panel if anything changed.
  // Returns the milliseconds until the next pass is needed (0 when the pass
  // ended for a waiting button, see setButtonWaiting(): the rest is fetched
  // in the next pass).
  int64_t step();

  // State used for the last frame.
  const ScreenState& state() const { return state_; }

  // Whether the start screen is shown (see enableStartScreen()).
  bool starting() const { return starting_; }

 private:
  struct Entry {
    Content* content;
    Freshness freshness;
    Scheduler::TaskId task = -1;  // -1: nothing to fetch
    bool has_result = false;      // for the start screen
    // For the system log and page.
    SourceReport report;
    int64_t failing_since_ms = 0;
    bool long_failure_logged = false;
    std::string logged_problem;  // problem of the last logged failure
    uint32_t period_successes = 0;
    uint32_t period_failures = 0;
    uint64_t period_ms = 0;  // sum of the durations
    uint32_t period_max_ms = 0;
    FetchTimes period_phases_max;  // longest of each phase this hour
    uint32_t period_rest_max_ms = 0;
  };

  // Runs one fetch and counts its result. Durations leave out the time in
  // checkpoints.
  void fetch(Entry& e, Scheduler::TaskId id, int64_t& wall_s);
  // For the system page: when the task is due next, as wall time.
  void noteNextFetch(SourceReport& r, Scheduler::TaskId id, int64_t now_ms, int64_t wall_s) const;
  // Whether data of a task that waits for the regular redraw arrived after
  // the minute of its slot (it is then drawn at once).
  bool arrivedLate(Scheduler::TaskId id, int64_t wall_s) const;
  void logSummary();
  // publishSourceReports() (core/system_report.h), only after a change.
  void publishReportsIfChanged();

  void buildState(int64_t now_ms, int64_t wall_s);
  // Whether the network is shown as connected at this time.
  bool networkShown(int64_t now_ms) const;
  // periodic_full: see RefreshPlanner::plan().
  void redraw(int64_t now_ms, bool periodic_full = true);
  // Ends the start screen when its time is over; true if it ended.
  bool checkStartEnd(int64_t now_ms);
  // Milliseconds since the start when the start screen ends at the latest,
  // -1 without a connection yet.
  int64_t startDeadlineMs() const;

  Clock& clock_;
  hal::Display& display_;
  ScreenRenderer& renderer_;
  RefreshPlanner planner_;
  Scheduler scheduler_;
  Scheduler::TaskId redraw_task_;
  std::vector<Entry> entries_;
  std::vector<SourceReport> published_;  // last copy for the settings page
  ScreenState state_;
  std::vector<uint8_t> shown_;  // frame on the panel; large, ends up in PSRAM
  FrameView shown_view_;
  bool network_connected_ = false;
  int64_t network_changed_ms_ = 0;  // last change of network_connected_
  bool network_shown_ = true;       // network as shown in the last frame
  bool force_redraw_ = true;
  // A page or notice changed (a button): drawn before due fetches.
  bool urgent_redraw_ = false;
  bool wall_valid_ = false;
  AccessNotice notice_;
  bool starting_ = false;
  bool start_redraw_ = false;        // network changed while starting
  int64_t first_connected_ms_ = -1;  // -1: not connected yet
  bool system_page_ = false;
  int64_t system_page_ms_ = 0;  // when it was opened
  int64_t next_summary_ms_ = kLogSummaryMs;
  // Refreshes of the panel this hour, for the "display" line of the summary.
  uint32_t period_partial_ = 0;
  uint32_t period_full_ = 0;
  uint32_t period_partial_max_ms_ = 0;
  uint32_t period_full_max_ms_ = 0;
  std::function<void()> summary_hook_;
  std::function<bool()> button_waiting_;
  bool fetching_ = false;       // in a fetch of step(): checkpoint() may draw
  bool redraw_wanted_ = false;  // force_redraw_ at the start of that fetch
};

}  // namespace core
