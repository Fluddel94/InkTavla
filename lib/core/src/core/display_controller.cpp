#include "core/display_controller.h"

#include <algorithm>
#include <cstdio>
#include <ctime>

#include "core/fault_counts.h"
#include "core/fetch_checkpoint.h"
#include "core/log_texts.h"
#include "core/syslog.h"
#include "core/time.h"

#if defined(ARDUINO)
#include <esp_random.h>
#endif

namespace core {

namespace {

uint32_t clampMs(int64_t ms) {
  return static_cast<uint32_t>(std::min<int64_t>(std::max<int64_t>(ms, 0), UINT32_MAX));
}

}  // namespace

int64_t SystemClock::monotonicMs() const { return core::monotonicMs(); }

int64_t SystemClock::wallTime() const { return static_cast<int64_t>(std::time(nullptr)); }

uint32_t SystemClock::randomNumber() const {
#if defined(ARDUINO)
  return esp_random();
#else
  return 0;
#endif
}

DisplayController::DisplayController(Clock& clock, hal::Display& display, ScreenRenderer& renderer,
                                     int full_refresh_minutes)
    : clock_(clock), display_(display), renderer_(renderer), planner_(full_refresh_minutes) {
  Schedule redraw;
  redraw.interval_s = 60;
  redraw.offset_s = kRedrawSecond;
  redraw_task_ = scheduler_.add(redraw);
}

void DisplayController::addContent(Content& content) {
  Entry e{&content, Freshness{}, -1, true};
  e.report.name = content.logName();
  if (!content.isSetUp()) {
    e.freshness.setNotSetUp(true);
  } else if (content.fetches()) {
    Schedule schedule = content.schedule();
    if (schedule.spread_s > 0 && schedule.offset_s >= 0) {
      schedule.offset_s += static_cast<int32_t>(clock_.randomNumber() % (schedule.spread_s + 1));
      // As the scheduler uses it (Scheduler::add() takes it modulo the interval).
      if (schedule.interval_s > 0) schedule.offset_s %= static_cast<int32_t>(schedule.interval_s);
      logInfo(content.logName(), "updates at second %d of every %u s",
              static_cast<int>(schedule.offset_s), static_cast<unsigned>(schedule.interval_s));
    }
    e.task = scheduler_.add(schedule);
    e.has_result = false;
  } else {
    e.freshness.success(0, 0);  // nothing to fetch: always up to date
  }
  entries_.push_back(e);
  force_redraw_ = true;
}

void DisplayController::enableStartScreen() {
  starting_ = true;
  force_redraw_ = true;
}

void DisplayController::setNetworkConnected(bool connected) {
  if (connected == network_connected_) return;
  network_connected_ = connected;
  network_changed_ms_ = clock_.monotonicMs();
  // A lost connection counts as a Wi-Fi drop (core/fault_counts.h).
  if (!connected) faultCounts().add(kWifiFaults, clock_.wallTime());
  if (connected && first_connected_ms_ < 0) first_connected_ms_ = network_changed_ms_;
  // The start screen tells whether it waits for Wi-Fi or for the data.
  if (starting_) start_redraw_ = true;
  // Attempts without a connection have failed; fetch again at once instead
  // of waiting for the next retry.
  if (connected) requestUpdate();
}

bool DisplayController::networkShown(int64_t now_ms) const {
  return network_connected_ || now_ms - network_changed_ms_ < kOfflineGraceMs;
}

void DisplayController::requestUpdate() {
  for (const Entry& e : entries_) {
    if (e.task >= 0) scheduler_.requestNow(e.task);
  }
}

void DisplayController::requestFullRefresh() {
  planner_.requestFull();
  force_redraw_ = true;
}

void DisplayController::setAccessNotice(const AccessNotice& notice) {
  if (notice == notice_) return;
  notice_ = notice;
  force_redraw_ = true;
  urgent_redraw_ = true;
}

void DisplayController::showSystemPage(bool show) {
  if (show == system_page_) return;
  system_page_ = show;
  system_page_ms_ = clock_.monotonicMs();
  planner_.requestFull();  // the whole screen changes
  force_redraw_ = true;
  urgent_redraw_ = true;
}

std::vector<SourceReport> DisplayController::sourceReports() const {
  const int64_t now_ms = clock_.monotonicMs();
  std::vector<SourceReport> result;
  for (const Entry& e : entries_) {
    if (!e.content->fetches()) continue;  // nothing fetched: no data source
    SourceReport r = e.report;
    r.state = e.freshness.state(now_ms);
    result.push_back(r);
  }
  return result;
}

void DisplayController::publishReportsIfChanged() {
  // Compared in place: a pass runs up to four times a second, and a copy
  // for the settings page is only needed when something changed.
  const int64_t now_ms = clock_.monotonicMs();
  size_t n = 0;
  bool same = true;
  for (const Entry& e : entries_) {
    if (!e.content->fetches()) continue;
    same = n < published_.size() && published_[n].state == e.freshness.state(now_ms) &&
           sameExceptState(published_[n], e.report);
    if (!same) break;
    n++;
  }
  if (same && n == published_.size()) return;
  published_ = sourceReports();
  publishSourceReports(published_);
}

bool DisplayController::arrivedLate(Scheduler::TaskId id, int64_t wall_s) const {
  // Data waiting for the next regular redraw came after the minute of its
  // slot had passed (e.g. behind a long fetch, or at the start): the redraw
  // that should have shown it is over, so draw it now.
  const Schedule& s = scheduler_.schedule(id);
  if (s.offset_s < 0 || !isValidUnixTime(wall_s)) return false;
  return wall_s % 60 < s.offset_s % 60;
}

uint32_t DisplayController::checkpoint() {
  // A redraw wanted before the fetch (e.g. KEY1) comes once, with the new
  // data, at the end of the pass, as in step(); a button waits for it.
  if (!fetching_ || shown_.empty() || redraw_wanted_) return 0;
  const int64_t start_ms = clock_.monotonicMs();
  bool draw = urgent_redraw_;
  urgent_redraw_ = false;
  if (scheduler_.isDue(redraw_task_, start_ms)) {
    scheduler_.markSuccess(redraw_task_, start_ms, clock_.wallTime());
    draw = true;
  }
  if (draw) redraw(start_ms, false);
  return clampMs(clock_.monotonicMs() - start_ms);
}

void DisplayController::fetch(Entry& e, Scheduler::TaskId id, int64_t& wall_s) {
  const int64_t before_ms = clock_.monotonicMs();
  const uint32_t held_before_ms = fetchHeldMs();
  takeFetchProblem();  // left over from a request outside the loop
  takeFetchTimes();
  takeFetchPause();
  fetching_ = true;
  redraw_wanted_ = force_redraw_;
  const bool ok = e.content->fetch(wall_s);
  fetching_ = false;
  const int64_t after_ms = clock_.monotonicMs();
  const FetchTimes times = takeFetchTimes();
  const uint32_t pause_s = takeFetchPause();
  wall_s = clock_.wallTime();
  const char* name = e.content->logName();
  SourceReport& r = e.report;
  r.last_duration_ms = clampMs(after_ms - before_ms - (fetchHeldMs() - held_before_ms));
  FetchTimes& m = e.period_phases_max;
  m.dns_ms = std::max(m.dns_ms, times.dns_ms);
  m.connect_ms = std::max(m.connect_ms, times.connect_ms);
  m.read_ms = std::max(m.read_ms, times.read_ms);
  const uint64_t http_ms = uint64_t{times.dns_ms} + times.connect_ms + times.read_ms;
  if (http_ms > 0 && r.last_duration_ms > http_ms) {
    e.period_rest_max_ms =
        std::max(e.period_rest_max_ms, static_cast<uint32_t>(r.last_duration_ms - http_ms));
  }
  // Without a network a failure is no result yet (start screen).
  if (ok || network_connected_) e.has_result = true;
  if (ok) {
    takeFetchProblem();
    r.successes++;
    e.period_successes++;
    e.period_ms += r.last_duration_ms;
    e.period_max_ms = std::max(e.period_max_ms, r.last_duration_ms);
    if (r.last_duration_ms >= e.content->slowFetchMs()) {
      logInfo(name, "slow fetch: %s", secondsText(r.last_duration_ms).c_str());
    }
    if (r.failures_in_row > 0) {
      logInfo(name, "works again after %u failed attempt%s (%s)",
              static_cast<unsigned>(r.failures_in_row), r.failures_in_row == 1 ? "" : "s",
              formatUptime((after_ms - e.failing_since_ms) / 1000).c_str());
    }
    r.failures_in_row = 0;
    r.last_success_wall_s = isValidUnixTime(wall_s) ? wall_s : 0;
    e.long_failure_logged = false;
    e.logged_problem.clear();
    r.last_bytes = times.bytes;
    e.freshness.success(after_ms, wall_s);
    scheduler_.markSuccess(id, after_ms, wall_s);
    noteNextFetch(r, id, after_ms, wall_s);
    return;
  }
  const std::string retry_after = takeRetryAfter();  // read before takeFetchProblem() clears it
  std::string problem = takeFetchProblem();
  if (!network_connected_) {
    problem = "no network";
  } else if (problem.empty()) {
    problem = "failed";
  }
  r.failures++;
  e.period_failures++;
  if (r.failures_in_row == 0) {
    // A fail is a series of failed attempts until the source works again;
    // it counts once, however often it is retried (core/fault_counts.h).
    e.failing_since_ms = before_ms;
    faultCounts().add(name, wall_s);
  }
  r.failures_in_row++;
  r.problem = problem;
  r.last_failure_wall_s = isValidUnixTime(wall_s) ? wall_s : 0;
  // A failing source is retried every few seconds: log the first failure
  // and a change of the reason, count the rest.
  if (r.failures_in_row == 1 || problem != e.logged_problem) {
    // With the Retry-After of an answer other than 200, for the diagnosis
    // of limits (e.g. MVG 429/509); not part of the problem, which the
    // status pages show.
    logWarning(name, "fetch failed: %s (%s)%s%s", problem.c_str(),
               secondsText(r.last_duration_ms).c_str(), retry_after.empty() ? "" : ", ",
               retry_after.c_str());
    e.logged_problem = problem;
  }
  if (!e.long_failure_logged && after_ms - e.failing_since_ms >= kLongFailureMs) {
    logError(name, "failing for %d min (%u attempts): %s",
             static_cast<int>((after_ms - e.failing_since_ms) / 60000),
             static_cast<unsigned>(r.failures_in_row), problem.c_str());
    e.long_failure_logged = true;
  }
  e.freshness.failure(after_ms);
  scheduler_.markFailure(id, after_ms, wall_s, pause_s);
  noteNextFetch(r, id, after_ms, wall_s);
}

void DisplayController::noteNextFetch(SourceReport& r, Scheduler::TaskId id, int64_t now_ms,
                                      int64_t wall_s) const {
  r.next_fetch_wall_s =
      isValidUnixTime(wall_s) ? wall_s + (scheduler_.msUntilDue(id, now_ms) + 999) / 1000 : 0;
}

void DisplayController::logSummary() {
  for (Entry& e : entries_) {
    const uint32_t total = e.period_successes + e.period_failures;
    if (total == 0) continue;
    logInfo(e.content->logName(), "%s",
            fetchSummaryText(e.period_successes, e.period_failures,
                             e.period_successes == 0 ? 0 : e.period_ms / e.period_successes,
                             e.period_max_ms)
                .c_str());
    const FetchTimes& m = e.period_phases_max;
    if (m.dns_ms + m.connect_ms + m.read_ms > 0) {
      logInfo(e.content->logName(), "%s",
              fetchPhasesText(m.dns_ms, m.connect_ms, m.read_ms, e.period_rest_max_ms).c_str());
    }
    e.period_successes = 0;
    e.period_failures = 0;
    e.period_ms = 0;
    e.period_max_ms = 0;
    e.period_phases_max = FetchTimes{};
    e.period_rest_max_ms = 0;
  }
  if (period_partial_ + period_full_ > 0) {
    logInfo("display", "%s",
            refreshSummaryText(period_partial_, period_partial_max_ms_, period_full_,
                               period_full_max_ms_)
                .c_str());
  }
  period_partial_ = period_full_ = 0;
  period_partial_max_ms_ = period_full_max_ms_ = 0;
  if (summary_hook_) summary_hook_();
}

int64_t DisplayController::step() {
  const int64_t now_ms = clock_.monotonicMs();
  int64_t wall_s = clock_.wallTime();
  // The start screen, if shown already, shows a new network state before
  // the fetches, which may take seconds.
  if (starting_ && start_redraw_ && !shown_.empty()) {
    start_redraw_ = false;
    redraw(now_ms);
  }
  start_redraw_ = false;
  bool redraw_needed = force_redraw_;

  // The first valid time (NTP) shows the date and realigns the schedule.
  if (isValidUnixTime(wall_s) != wall_valid_) {
    wall_valid_ = isValidUnixTime(wall_s);
    if (wall_valid_) logInfo("time", "clock set (NTP)");
    redraw_needed = true;
  }

  if (system_page_ && now_ms - system_page_ms_ >= kSystemPageMs) {
    showSystemPage(false);
    redraw_needed = true;
  }
  if (now_ms >= next_summary_ms_) {
    logSummary();
    while (next_summary_ms_ <= now_ms) next_summary_ms_ += kLogSummaryMs;
  }

  // A page or notice opened or closed by a button is shown before the
  // fetches, which may take seconds.
  if (urgent_redraw_ && !shown_.empty()) {
    redraw(now_ms);
    redraw_needed = false;
  }
  urgent_redraw_ = false;

  bool stopped = false;  // a button waits (setButtonWaiting())
  bool before_network = false;
  const std::vector<Scheduler::TaskId> due = scheduler_.due(now_ms);
  for (Scheduler::TaskId id : due) {
    if (id != redraw_task_) continue;
    scheduler_.markSuccess(id, now_ms, wall_s);
    // The regular redraw (clock, minutes) comes before the fetches, so it
    // never waits for one. Not if a redraw is wanted anyway (e.g. KEY1:
    // fetch everything now): then once, with the new data, after them.
    if (!shown_.empty() && !redraw_needed) {
      redraw(now_ms);
    } else {
      redraw_needed = true;
    }
  }
  for (Scheduler::TaskId id : due) {
    if (id == redraw_task_) continue;
    for (Entry& e : entries_) {
      if (e.task != id || stopped) continue;
      if (first_connected_ms_ < 0) {
        // Before the first connection since the start nothing is fetched:
        // no failed attempt, no log line, no fault. The data counts as
        // failing for the screen (as before), and everything is fetched at
        // once when the network is up (setNetworkConnected()).
        e.freshness.failure(now_ms);
        before_network = true;
        continue;
      }
      if (button_waiting_ && button_waiting_()) {
        stopped = true;  // the rest stays due for the next pass
        continue;
      }
      // A fetch may take seconds (network); fetch() uses the time after it.
      // Data that is not drawn at once waits for the next regular redraw
      // unless it is the first or comes after a failure.
      const bool quiet = !e.content->drawsAtOnce() && e.has_result && e.report.failures_in_row == 0;
      fetch(e, id, wall_s);
      if (!quiet || e.report.failures_in_row > 0 || arrivedLate(id, wall_s)) {
        redraw_needed = true;
      }
    }
  }

  // A reconnection is shown at once, a lost connection after the grace
  // period.
  const int64_t end_ms = clock_.monotonicMs();
  if (networkShown(end_ms) != network_shown_) {
    network_shown_ = !network_shown_;
    redraw_needed = true;
  }
  if (checkStartEnd(end_ms)) redraw_needed = true;
  if (redraw_needed) redraw(end_ms);
  int64_t wait = scheduler_.msUntilNextDue(clock_.monotonicMs());
  // The sources waiting for the network stay due: do not spin.
  if (before_network && wait == 0) wait = kNoNetworkPollMs;
  const int64_t deadline = startDeadlineMs();
  if (starting_ && deadline >= 0) {
    const int64_t until = std::max<int64_t>(deadline - clock_.monotonicMs(), 0);
    wait = wait < 0 ? until : std::min(wait, until);
  }
  if (!network_connected_ && network_shown_) {
    // Wake up when the grace period ends.
    const int64_t until = network_changed_ms_ + kOfflineGraceMs - clock_.monotonicMs();
    wait = wait < 0 ? until : std::min(wait, std::max<int64_t>(until, 0));
  }
  const int64_t now_after = clock_.monotonicMs();
  int64_t until = next_summary_ms_ - now_after;
  if (system_page_) until = std::min(until, system_page_ms_ + kSystemPageMs - now_after);
  wait = wait < 0 ? std::max<int64_t>(until, 0) : std::min(wait, std::max<int64_t>(until, 0));
  publishReportsIfChanged();
  return stopped ? 0 : wait;
}

int64_t DisplayController::startDeadlineMs() const {
  if (first_connected_ms_ < 0) return -1;
  return std::max(kStartMaxMs, first_connected_ms_ + kStartAfterConnectMs);
}

bool DisplayController::checkStartEnd(int64_t now_ms) {
  if (!starting_) return false;
  bool done =
      notice_.mode == AccessMode::kWifiNotSetUp || notice_.mode == AccessMode::kWifiNotConnected;
  if (!done && network_connected_) {
    done = std::all_of(entries_.begin(), entries_.end(),
                       [](const Entry& e) { return e.has_result; }) ||
           now_ms >= startDeadlineMs();
  }
  if (!done) return false;
  starting_ = false;
  planner_.requestFull();  // the whole screen changes
  return true;
}

void DisplayController::buildState(int64_t now_ms, int64_t wall_s) {
  state_.wall_s = wall_s;
  state_.network_connected = network_shown_;
  state_.notice = notice_;
  state_.starting = starting_;
  state_.network_up = network_connected_;
  state_.system_page = system_page_;
  state_.contents.clear();
  for (const Entry& e : entries_) {
    state_.contents.push_back({e.freshness.state(now_ms), e.freshness.lastSuccessWall()});
  }
}

void DisplayController::redraw(int64_t now_ms, bool periodic_full) {
  force_redraw_ = false;
  buildState(now_ms, clock_.wallTime());
  const FrameView frame = renderer_.render(state_);
  const RefreshPlan plan =
      planner_.plan(shown_view_, frame, renderer_.areas(), now_ms, periodic_full);
  if (!plan.needed()) return;
  const int64_t before_ms = clock_.monotonicMs();
  display_.show(frame.data, frame.stride, plan.mode, plan.regions.data(), plan.regions.size());
  const uint32_t took_ms = clampMs(clock_.monotonicMs() - before_ms);
  if (plan.mode == hal::Refresh::kFull) {
    period_full_++;
    period_full_max_ms_ = std::max(period_full_max_ms_, took_ms);
  } else {
    period_partial_++;
    period_partial_max_ms_ = std::max(period_partial_max_ms_, took_ms);
  }
  planner_.done(plan, now_ms);
  shown_.assign(frame.data, frame.data + frame.stride * frame.height);
  shown_view_ = {shown_.data(), frame.width, frame.height, frame.stride};
}

}  // namespace core
