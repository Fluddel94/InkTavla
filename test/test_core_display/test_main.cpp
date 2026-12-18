// Unit tests for the display controller and its parts (core/freshness.h,
// core/refresh.h, core/display_controller.h) with a simulated clock, a
// simulated panel and fake contents.

#include <unity.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "core/display_controller.h"
#include "core/fault_counts.h"
#include "core/fetch_checkpoint.h"
#include "core/freshness.h"
#include "core/refresh.h"
#include "core/syslog.h"
#include "hal/png_display.h"

using core::DataState;
using core::Freshness;

namespace {

constexpr int64_t kWall = 1792440000;  // 2026-10-19 20:00:00 UTC (second 0)

class FakeClock : public core::Clock {
 public:
  int64_t monotonicMs() const override { return ms; }
  int64_t wallTime() const override { return wall_valid ? kWall + ms / 1000 : 0; }
  void advance(int64_t delta_ms) { ms += delta_ms; }

  int64_t ms = 0;
  bool wall_valid = true;
};

class FakeContent : public core::Content {
 public:
  explicit FakeContent(bool fetches = true, bool set_up = true)
      : fetches_(fetches), set_up_(set_up) {}
  bool fetches() const override { return fetches_; }
  core::Schedule schedule() const override { return sched; }
  bool isSetUp() const override { return set_up_; }
  bool drawsAtOnce() const override { return at_once; }
  bool fetch(int64_t wall_s) override {
    calls.push_back(wall_s);
    if (!succeed && !problem.empty()) core::noteFetchProblem("%s", problem.c_str());
    if (!succeed && answered) core::noteRetryAfter(retry_after);
    if (times.dns_ms + times.connect_ms + times.read_ms + times.bytes > 0) {
      core::noteFetchTimes(times.dns_ms, times.connect_ms, times.read_ms, times.bytes);
    }
    if (pause_s > 0) core::noteFetchPause(pause_s);
    return succeed;
  }
  const char* logName() const override { return "test"; }

  bool succeed = true;
  std::string problem;
  std::vector<int64_t> calls;
  core::Schedule sched{60, 1, 10};
  bool at_once = true;
  core::FetchTimes times;  // noted as if the HTTP functions had
  uint32_t pause_s = 0;    // noted as after HTTP 429
  bool answered = false;   // noted Retry-After as after an answer other than 200
  const char* retry_after = nullptr;

 private:
  bool fetches_;
  bool set_up_;
};

// A source that takes `duration_ms` like a slow download (the calendar):
// it advances the clock in steps of 100 ms and runs core::fetchCheckpoint()
// in between, like the body reader of core/http.cpp.
class SlowContent : public core::Content {
 public:
  SlowContent(FakeClock& clock, const std::vector<core::ScreenState>& frames)
      : clock_(clock), frames_(frames) {}
  bool fetches() const override { return true; }
  core::Schedule schedule() const override { return {60, 1, 10}; }
  bool fetch(int64_t) override {
    started_ms.push_back(clock_.ms);
    frames_before.push_back(frames_.size());
    for (int64_t t = 0; t < duration_ms; t += 100) {
      if (on_step) on_step(t);
      core::fetchCheckpoint();
      clock_.advance(100);
    }
    frames_after.push_back(frames_.size());
    return true;
  }
  const char* logName() const override { return "test"; }

  int64_t slowFetchMs() const override { return slow_ms; }

  int64_t duration_ms = 5000;
  int64_t slow_ms = core::Content::kDefaultSlowFetchMs;
  std::vector<int64_t> started_ms;
  std::vector<size_t> frames_before;     // frames drawn before each fetch
  std::vector<size_t> frames_after;      // and after it
  std::function<void(int64_t)> on_step;  // e.g. a button in the middle of the fetch

 private:
  FakeClock& clock_;
  const std::vector<core::ScreenState>& frames_;
};

// Renders a 16 x 8 frame: one 8 x 8 area per content, black if its state is
// kFresh, white otherwise; remembers the states it was given.
class FakeRenderer : public core::ScreenRenderer {
 public:
  core::FrameView render(const core::ScreenState& state) override {
    frame.assign(2 * 8, 0);
    for (size_t i = 0; i < state.contents.size() && i < 2; i++) {
      const bool black = state.contents[i].state == DataState::kFresh;
      for (int y = 0; y < 8; y++) frame[y * 2 + i] = black ? 0xFF : 0x00;
    }
    states.push_back(state);
    return {frame.data(), 16, 8, 2};
  }
  std::vector<hal::Rect> areas() const override { return {{0, 0, 8, 8}, {8, 0, 8, 8}}; }

  std::vector<uint8_t> frame;
  std::vector<core::ScreenState> states;
};

// Texts of the log entries of the area "test" after the running number seq.
std::vector<std::string> logged(uint32_t seq, core::LogLevel level = core::LogLevel::kInfo) {
  std::vector<std::string> result;
  core::LogEntry e;
  while (core::systemLog().next(seq, e)) {
    seq = e.seq;
    if (std::string(e.area) == "test" && e.level == level) result.push_back(e.text);
  }
  return result;
}

std::vector<std::string> loggedIn(uint32_t seq, const char* area) {
  std::vector<std::string> result;
  core::LogEntry e;
  while (core::systemLog().next(seq, e)) {
    seq = e.seq;
    if (std::string(e.area) == area) result.push_back(e.text);
  }
  return result;
}

uint32_t lastSeq() {
  const std::vector<core::LogEntry> n = core::systemLog().newest(1);
  return n.empty() ? 0 : n[0].seq;
}

core::FrameView view(const std::vector<uint8_t>& data, uint16_t w, uint16_t h) {
  return {data.data(), w, h, static_cast<size_t>((w + 7) / 8)};
}

}  // namespace

void setUp() {}
// A failed test must not leave hooks pointing to its stack.
void tearDown() {
  core::setFetchCheckpoint(nullptr);
  core::setLogClock(nullptr, nullptr);
}

// --- Freshness ----------------------------------------------------------------

void test_freshness_bridges_short_failures() {
  Freshness f;
  TEST_ASSERT_TRUE(f.state(0) == DataState::kWaiting);
  f.success(1000, kWall);
  TEST_ASSERT_TRUE(f.state(1000) == DataState::kFresh);
  f.failure(61000);
  f.failure(71000);  // counts from the first failure
  TEST_ASSERT_TRUE(f.state(120999) == DataState::kFresh);
  TEST_ASSERT_TRUE(f.state(121000) == DataState::kStale);
  TEST_ASSERT_EQUAL_INT64(kWall, f.lastSuccessWall());
  f.success(130000, kWall + 129);
  TEST_ASSERT_TRUE(f.state(130000) == DataState::kFresh);
  TEST_ASSERT_EQUAL_INT64(kWall + 129, f.lastSuccessWall());
}

void test_freshness_without_data() {
  Freshness f;
  f.failure(0);
  TEST_ASSERT_TRUE(f.state(59999) == DataState::kWaiting);
  TEST_ASSERT_TRUE(f.state(60000) == DataState::kNoData);
  f.success(70000, 0);  // clock not synchronised yet
  TEST_ASSERT_TRUE(f.state(70000) == DataState::kFresh);
  TEST_ASSERT_EQUAL_INT64(0, f.lastSuccessWall());
  f.setNotSetUp(true);
  TEST_ASSERT_TRUE(f.state(70000) == DataState::kNotSetUp);
}

// --- Refresh planning -----------------------------------------------------------

void test_region_differs_checks_only_the_region() {
  std::vector<uint8_t> a(3 * 4, 0), b(3 * 4, 0);  // 20 x 4
  b[1 * 3 + 1] = 0x01;                            // pixel x = 15, y = 1
  const auto va = view(a, 20, 4), vb = view(b, 20, 4);
  TEST_ASSERT_TRUE(core::regionDiffers(va, vb, {15, 1, 1, 1}));
  TEST_ASSERT_TRUE(core::regionDiffers(va, vb, {0, 0, 20, 4}));
  TEST_ASSERT_FALSE(core::regionDiffers(va, vb, {0, 0, 15, 4}));   // left of it
  TEST_ASSERT_FALSE(core::regionDiffers(va, vb, {16, 0, 4, 4}));   // right of it
  TEST_ASSERT_FALSE(core::regionDiffers(va, vb, {15, 2, 1, 2}));   // below
  TEST_ASSERT_FALSE(core::regionDiffers(va, vb, {30, 0, 10, 4}));  // outside
}

void test_planner_full_first_then_partial_then_full_after_interval() {
  core::RefreshPlanner planner(60);
  std::vector<uint8_t> a(2 * 8, 0), b(2 * 8, 0);
  b[0] = 0x80;  // area 0 changed
  const std::vector<hal::Rect> areas{{0, 0, 8, 8}, {8, 0, 8, 8}};

  core::RefreshPlan p = planner.plan({}, view(a, 16, 8), areas, 0);
  TEST_ASSERT_TRUE(p.mode == hal::Refresh::kFull);
  TEST_ASSERT_TRUE(p.needed());
  planner.done(p, 0);

  p = planner.plan(view(a, 16, 8), view(a, 16, 8), areas, 1000);
  TEST_ASSERT_FALSE(p.needed());  // nothing changed

  p = planner.plan(view(a, 16, 8), view(b, 16, 8), areas, 1000);
  TEST_ASSERT_TRUE(p.mode == hal::Refresh::kPartial);
  TEST_ASSERT_EQUAL_size_t(1, p.regions.size());
  TEST_ASSERT_EQUAL_INT(0, p.regions[0].x);
  planner.done(p, 1000);

  // After the interval the next change gives a full refresh.
  p = planner.plan(view(a, 16, 8), view(b, 16, 8), areas, 3600000);
  TEST_ASSERT_TRUE(p.mode == hal::Refresh::kFull);
  planner.done(p, 3600000);
  p = planner.plan(view(b, 16, 8), view(a, 16, 8), areas, 3601000);
  TEST_ASSERT_TRUE(p.mode == hal::Refresh::kPartial);
}

// --- Display controller ----------------------------------------------------------

void test_controller_first_step_fetches_and_shows_full() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  FakeContent header(false);
  c.addContent(a);
  c.addContent(header);

  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_size_t(1, a.calls.size());
  TEST_ASSERT_EQUAL_size_t(1, display.updates().size());
  TEST_ASSERT_TRUE(display.updates()[0].mode == hal::Refresh::kFull);
  TEST_ASSERT_GREATER_THAN_size_t(1, c.state().contents.size());
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kFresh);
  TEST_ASSERT_TRUE(c.state().contents[1].state == DataState::kFresh);  // nothing to fetch
  TEST_ASSERT_EQUAL_HEX8(0xFF, display.panel()[0]);
}

void test_controller_waits_until_second_1_and_skips_unchanged_frames() {
  FakeClock clock;
  clock.ms = 20000;  // 20:00:20
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);  // else the offline grace period ends earlier

  c.step();
  // Next pass at 20:01:01 (fetch and redraw).
  const int64_t wait = c.step();
  TEST_ASSERT_EQUAL_INT64(41000, wait);
  clock.advance(wait);
  c.step();
  TEST_ASSERT_EQUAL_size_t(2, a.calls.size());
  TEST_ASSERT_EQUAL_INT64(kWall + 61, a.calls[1]);
  // Same frame: no further refresh of the panel. Drawn before the fetch (the
  // clock never waits for a fetch) and again after it, not shown.
  TEST_ASSERT_EQUAL_size_t(1, display.updates().size());
  TEST_ASSERT_EQUAL_size_t(3, renderer.states.size());
}

void test_controller_bridges_failures_then_shows_age() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();  // success at 20:00:00
  a.succeed = false;

  // Failures after 10, 20, 40 s (up to the next regular slot); the data
  // counts as fresh for 60 s.
  while (clock.ms < 200000) {
    const int64_t wait = c.step();
    TEST_ASSERT_FALSE(c.state().contents.empty());
    if (c.state().contents[0].state != DataState::kFresh) break;
    clock.advance(std::max<int64_t>(wait, 1));
  }
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kStale);
  TEST_ASSERT_EQUAL_INT64(kWall, c.state().contents[0].last_success_wall_s);
  // First failure at 20:00:01 (second 1), retries after 10 and 20 s, then
  // the regular slot; stale from the attempt 60 s after the first failure.
  TEST_ASSERT_EQUAL_INT64(61000, clock.ms);
  TEST_ASSERT_EQUAL_size_t(5, a.calls.size());
  // The change to stale was shown as a partial refresh.
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kPartial);

  a.succeed = true;
  clock.advance(c.step());
  c.step();
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kFresh);
}

void test_controller_not_set_up_is_never_fetched() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a(true, false);
  c.addContent(a);
  c.setNetworkConnected(true);
  for (int i = 0; i < 5; i++) clock.advance(c.step());
  TEST_ASSERT_EQUAL_size_t(0, a.calls.size());
  TEST_ASSERT_FALSE(c.state().contents.empty());
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kNotSetUp);
}

void test_controller_one_failing_content_does_not_stop_others() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent bad, good;
  bad.succeed = false;
  c.addContent(bad);
  c.addContent(good);
  c.setNetworkConnected(true);
  for (int i = 0; i < 30; i++) clock.advance(std::max<int64_t>(c.step(), 1));
  TEST_ASSERT_GREATER_THAN_size_t(1, c.state().contents.size());
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kNoData);
  TEST_ASSERT_TRUE(c.state().contents[1].state == DataState::kFresh);
  TEST_ASSERT_TRUE(good.calls.size() >= 2);
  TEST_ASSERT_TRUE(bad.calls.size() > good.calls.size());  // retried every 10 s
}

void test_controller_redraws_on_network_change_and_request() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.step();
  // Before the first connection the network counts as connected for the
  // grace period (no Wi-Fi symbol struck through while starting).
  TEST_ASSERT_TRUE(renderer.states.back().network_connected);
  const size_t fetched = a.calls.size();
  // Connecting fetches at once instead of waiting for the next retry.
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_size_t(fetched + 1, a.calls.size());
  TEST_ASSERT_TRUE(renderer.states.back().network_connected);
  // Reporting the same state again does not fetch again.
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_size_t(fetched + 1, a.calls.size());
  c.requestUpdate();
  c.step();
  TEST_ASSERT_EQUAL_size_t(fetched + 2, a.calls.size());
}

void test_controller_shows_a_lost_connection_after_the_grace_period() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  clock.advance(5000);
  c.setNetworkConnected(false);
  c.step();
  TEST_ASSERT_TRUE(renderer.states.back().network_connected);  // short dropout: not shown
  // The controller wakes up at the end of the grace period by itself.
  const int64_t wait = c.step();
  TEST_ASSERT_TRUE(wait <= core::DisplayController::kOfflineGraceMs);
  clock.advance(core::DisplayController::kOfflineGraceMs - 1);
  c.step();
  TEST_ASSERT_TRUE(c.state().network_connected);
  clock.advance(1);
  const size_t drawn = renderer.states.size();
  c.step();
  TEST_ASSERT_EQUAL_size_t(drawn + 1, renderer.states.size());
  TEST_ASSERT_FALSE(renderer.states.back().network_connected);
  // A reconnection is shown at once.
  clock.advance(1000);
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_TRUE(renderer.states.back().network_connected);
  // A dropout shorter than the grace period is never shown.
  c.setNetworkConnected(false);
  clock.advance(30000);
  c.step();
  c.setNetworkConnected(true);
  clock.advance(40000);
  c.step();
  TEST_ASSERT_TRUE(renderer.states.back().network_connected);
}

void test_controller_counts_the_grace_period_from_the_start() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.step();
  clock.advance(59000);
  c.step();
  TEST_ASSERT_TRUE(c.state().network_connected);
  clock.advance(1000);
  c.step();
  TEST_ASSERT_FALSE(c.state().network_connected);
}

void test_controller_start_screen_waits_for_the_network_and_first_results() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  FakeContent b;
  FakeContent header(false);
  c.addContent(a);
  c.addContent(b);
  c.addContent(header);
  c.enableStartScreen();
  a.succeed = false;
  b.succeed = false;

  // Without a network nothing is fetched: the start screen stays, also
  // after the time limit.
  c.step();
  TEST_ASSERT_TRUE(c.state().starting);
  TEST_ASSERT_FALSE(c.state().network_up);
  clock.advance(60000);
  c.step();
  TEST_ASSERT_TRUE(c.starting());

  // Connected: a's data and b's failure are both results.
  a.succeed = true;
  const size_t before = display.updates().size();
  const size_t drawn = renderer.states.size();
  c.setNetworkConnected(true);
  c.step();
  // Drawn once more before the fetches: "loading data" instead of "waiting
  // for Wi-Fi".
  TEST_ASSERT_TRUE(renderer.states.size() >= drawn + 2);
  TEST_ASSERT_TRUE(renderer.states[drawn].starting);
  TEST_ASSERT_TRUE(renderer.states[drawn].network_up);
  TEST_ASSERT_FALSE(c.starting());
  TEST_ASSERT_FALSE(c.state().starting);
  TEST_ASSERT_TRUE(c.state().network_up);
  TEST_ASSERT_EQUAL_size_t(before + 1, display.updates().size());
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kFull);
}

void test_controller_start_screen_ends_with_a_wifi_notice() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a(true, false);  // not set up: nothing to wait for
  c.addContent(a);
  c.enableStartScreen();
  c.step();
  TEST_ASSERT_TRUE(c.starting());  // no network yet
  core::AccessNotice notice;
  notice.mode = core::AccessMode::kWifiNotConnected;
  c.setAccessNotice(notice);
  c.step();
  TEST_ASSERT_FALSE(c.starting());
}

// A source that never has a result (here no fetch ever runs) ends the
// start screen 20 s after the start, or 15 s after a later first
// connection.
void test_controller_start_screen_ends_at_its_time_limit() {
  for (const int64_t connect_ms : {int64_t{0}, int64_t{10000}}) {
    FakeClock clock;
    hal::PngDisplay display(16, 8);
    FakeRenderer renderer;
    core::DisplayController c(clock, display, renderer, 60);
    FakeContent a;
    c.addContent(a);
    c.enableStartScreen();
    c.setButtonWaiting([] { return true; });
    const int64_t end_ms = connect_ms == 0 ? 20000 : connect_ms + 15000;
    while (clock.ms < end_ms + 1000) {
      if (clock.ms >= connect_ms) c.setNetworkConnected(true);
      c.step();
      TEST_ASSERT_EQUAL(clock.ms < end_ms, c.starting());
      clock.advance(100);
    }
    TEST_ASSERT_EQUAL(0, a.calls.size());
  }
}

void test_controller_without_wall_clock_uses_plain_intervals() {
  FakeClock clock;
  clock.wall_valid = false;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_INT64(60000, c.step());
  // NTP arrives: redraw at once.
  const size_t drawn = renderer.states.size();
  clock.wall_valid = true;
  clock.advance(1000);
  c.step();
  TEST_ASSERT_EQUAL_size_t(drawn + 1, renderer.states.size());
}

// Retry-After goes into the log line of a failed fetch, not into the
// problem that the status pages show; the line stays within the log text.
void test_controller_logs_retry_after() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  const uint32_t seq = lastSeq();
  c.step();
  a.succeed = false;
  a.problem = "HTTP 509";
  a.answered = true;
  while (clock.ms < 100000) clock.advance(std::max<int64_t>(c.step(), 1));
  a.problem = "HTTP 429";
  a.retry_after = "Tue, 08 Dec 2026 17:22:00 GMT";
  while (clock.ms < 200000) clock.advance(std::max<int64_t>(c.step(), 1));
  const std::vector<std::string> w = logged(seq, core::LogLevel::kWarning);
  TEST_ASSERT_EQUAL_size_t(2, w.size());
  TEST_ASSERT_EQUAL_STRING("fetch failed: HTTP 509 (0.0 s), no retry-after", w[0].c_str());
  TEST_ASSERT_EQUAL_STRING(
      "fetch failed: HTTP 429 (0.0 s), retry-after Tue, 08 Dec 2026 17:22:00 GMT", w[1].c_str());
  // Fits with a two-digit duration ("12.3 s", the limit of the requests).
  TEST_ASSERT_TRUE(w[1].size() + 1 < core::kLogTextSize);
  TEST_ASSERT_FALSE(c.sourceReports().empty());
  TEST_ASSERT_EQUAL_STRING("HTTP 429", c.sourceReports()[0].problem.c_str());
  core::setLogClock(nullptr, nullptr);
}

void test_controller_logs_failures_once_and_the_recovery() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  const uint32_t seq = lastSeq();
  c.step();
  a.succeed = false;
  a.problem = "HTTP 503";
  // Retries for 10 minutes (10, 20, 40 s, then every minute): one warning
  // only.
  while (clock.ms < 600000) clock.advance(std::max<int64_t>(c.step(), 1));
  std::vector<std::string> w = logged(seq, core::LogLevel::kWarning);
  TEST_ASSERT_EQUAL_size_t(1, w.size());
  TEST_ASSERT_EQUAL_STRING("fetch failed: HTTP 503 (0.0 s)", w[0].c_str());
  // Another reason is logged again.
  a.problem = "timed out after 0 bytes";
  while (clock.ms < 700000) clock.advance(std::max<int64_t>(c.step(), 1));
  TEST_ASSERT_EQUAL_size_t(2, logged(seq, core::LogLevel::kWarning).size());
  // After 30 minutes once as an error.
  while (clock.ms < 2000000) clock.advance(std::max<int64_t>(c.step(), 1));
  const std::vector<std::string> e = logged(seq, core::LogLevel::kError);
  TEST_ASSERT_EQUAL_size_t(1, e.size());
  TEST_ASSERT_EQUAL_STRING("failing for 30 min (33 attempts): timed out after 0 bytes",
                           e[0].c_str());
  TEST_ASSERT_FALSE(c.sourceReports().empty());
  const core::SourceReport r = c.sourceReports()[0];
  TEST_ASSERT_EQUAL_STRING("test", r.name.c_str());
  TEST_ASSERT_TRUE(r.failures_in_row > 30);
  TEST_ASSERT_EQUAL_STRING("timed out after 0 bytes", r.problem.c_str());
  TEST_ASSERT_TRUE(r.state == DataState::kStale);
  TEST_ASSERT_FALSE(core::publishedSourceReports().empty());
  TEST_ASSERT_EQUAL_STRING("timed out after 0 bytes",
                           core::publishedSourceReports()[0].problem.c_str());
  TEST_ASSERT_TRUE(core::publishedSourceReports()[0].state == DataState::kStale);
  // Works again: one line with the count and the time.
  a.succeed = true;
  const unsigned failures = r.failures_in_row;
  clock.advance(std::max<int64_t>(c.step(), 1));
  c.step();
  const std::vector<std::string> i = logged(seq);
  TEST_ASSERT_FALSE(i.empty());
  char expected[96];
  std::snprintf(expected, sizeof(expected), "works again after %u failed attempts (0:3",
                failures);  // 33-34 min
  TEST_ASSERT_EQUAL_STRING_LEN(expected, i.back().c_str(), std::strlen(expected));
  TEST_ASSERT_EQUAL(0, c.sourceReports()[0].failures_in_row);
  // The published copy for the settings page is the same (copied again
  // after the change).
  TEST_ASSERT_EQUAL(1, core::publishedSourceReports().size());
  TEST_ASSERT_EQUAL(0, core::publishedSourceReports()[0].failures_in_row);
  TEST_ASSERT_TRUE(core::publishedSourceReports()[0].state == DataState::kFresh);
  core::setLogClock(nullptr, nullptr);
}

void test_controller_reports_only_fetching_sources() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent fixed(false);  // nothing to fetch, e.g. the Wi-Fi QR code
  FakeContent a;
  c.addContent(fixed);
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_size_t(1, c.sourceReports().size());
  TEST_ASSERT_EQUAL_size_t(1, core::publishedSourceReports().size());
  TEST_ASSERT_TRUE(c.sourceReports()[0].last_success_wall_s > 0);
}

// The system page shows the size of the last answer and the next fetch.
void test_controller_reports_size_and_next_fetch() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;  // every minute at second 1
  a.times.bytes = 21500;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  const core::SourceReport r = c.sourceReports()[0];
  TEST_ASSERT_EQUAL_UINT32(21500, r.last_bytes);
  TEST_ASSERT_GREATER_THAN(r.last_success_wall_s, r.next_fetch_wall_s);
  TEST_ASSERT_LESS_OR_EQUAL(r.last_success_wall_s + 61, r.next_fetch_wall_s);
  TEST_ASSERT_EQUAL(1, r.next_fetch_wall_s % 60);
}

void test_controller_logs_a_summary_every_hour() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  int hooks = 0;
  c.setSummaryHook([&] { hooks++; });
  const uint32_t seq = lastSeq();
  while (clock.ms < core::DisplayController::kLogSummaryMs + 1000) {
    clock.advance(std::max<int64_t>(c.step(), 1));
  }
  const std::vector<std::string> i = logged(seq);
  TEST_ASSERT_EQUAL_size_t(1, i.size());
  TEST_ASSERT_EQUAL_STRING("last hour: 61 ok, 0 failed, avg 0.0, max 0.0 s", i[0].c_str());
  TEST_ASSERT_EQUAL(1, hooks);
  core::setLogClock(nullptr, nullptr);
}

void test_controller_system_page_closes_after_two_minutes() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  clock.advance(c.step());
  const int64_t opened = clock.ms;
  c.showSystemPage(true);
  c.step();
  TEST_ASSERT_TRUE(renderer.states.back().system_page);
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kFull);
  while (clock.ms < 200000) {
    const int64_t wait = c.step();
    if (!c.systemPageShown()) break;
    clock.advance(std::max<int64_t>(wait, 1));
  }
  TEST_ASSERT_FALSE(c.systemPageShown());
  TEST_ASSERT_EQUAL_INT64(opened + core::DisplayController::kSystemPageMs, clock.ms);
  TEST_ASSERT_FALSE(renderer.states.back().system_page);
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kFull);
}

// During a long fetch the checkpoints draw the due minute and a page
// asked for by a button (KEY2), with the old data of the fetching source;
// the durations leave the time of these refreshes out.
void test_controller_draws_in_the_checkpoints_of_a_long_fetch() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  SlowContent slow(clock, renderer.states);
  c.addContent(slow);
  c.setNetworkConnected(true);
  core::setFetchCheckpoint([&]() -> uint32_t {
    const size_t before = renderer.states.size();
    uint32_t ms = c.checkpoint();
    if (renderer.states.size() > before) {
      clock.advance(800);  // a partial refresh of the panel
      ms += 800;
    }
    return ms;
  });
  clock.advance(c.step());  // first fetch: nothing shown yet, nothing drawn
  TEST_ASSERT_FALSE(slow.frames_before.empty());
  TEST_ASSERT_FALSE(slow.frames_after.empty());
  TEST_ASSERT_EQUAL(slow.frames_before[0], slow.frames_after[0]);

  slow.duration_ms = 130000;  // over two minutes
  slow.on_step = [&](int64_t t) {
    if (t == 300) c.showSystemPage(true);  // KEY2 in a checkpoint (src/main.cpp)
  };
  c.requestUpdate();
  c.step();
  TEST_ASSERT_GREATER_THAN_size_t(1, slow.frames_before.size());
  TEST_ASSERT_GREATER_THAN_size_t(1, slow.frames_after.size());
  const size_t from = slow.frames_before[1];
  const size_t to = slow.frames_after[1];
  TEST_ASSERT_EQUAL(from + 3, to);  // the page, then the minutes 1 and 2
  TEST_ASSERT_TRUE(renderer.states[from].system_page);
  TEST_ASSERT_EQUAL_INT64(1, renderer.states[from + 1].wall_s % 60);
  TEST_ASSERT_EQUAL_INT64(1, renderer.states[from + 2].wall_s % 60);
  TEST_ASSERT_TRUE(renderer.states[from + 2].wall_s - renderer.states[from + 1].wall_s == 60);
  TEST_ASSERT_FALSE(c.sourceReports().empty());
  const core::SourceReport report = c.sourceReports()[0];
  TEST_ASSERT_EQUAL_UINT32(130000, report.last_duration_ms);
  TEST_ASSERT_EQUAL_UINT32(2, report.successes);
}

// Renders the parity of the minute into the first area (a changing clock).
class MinuteRenderer : public core::ScreenRenderer {
 public:
  core::FrameView render(const core::ScreenState& state) override {
    frame.assign(2 * 8, 0);
    if (state.wall_s / 60 % 2 == 0) frame[0] = 0xFF;
    return {frame.data(), 16, 8, 2};
  }
  std::vector<hal::Rect> areas() const override { return {{0, 0, 8, 8}, {8, 0, 8, 8}}; }
  std::vector<uint8_t> frame;
};

// The periodic full refresh never comes in a checkpoint, it waits for the
// end of the fetch; a redraw wanted anyway (KEY1 before the pass) comes once
// after the fetch.
void test_controller_checkpoints_leave_full_refreshes_to_the_end() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  MinuteRenderer renderer;
  core::DisplayController c(clock, display, renderer, 1);  // full every minute
  std::vector<core::ScreenState> unused;
  SlowContent slow(clock, unused);
  c.addContent(slow);
  c.setNetworkConnected(true);
  core::setFetchCheckpoint([&] { return c.checkpoint(); });
  clock.advance(c.step());
  TEST_ASSERT_EQUAL_size_t(1, display.updates().size());

  slow.duration_ms = 190000;  // to 03:15
  c.requestUpdate();
  c.step();
  // Minutes 1, 2 and 3 in checkpoints: partial, though a full refresh is
  // due since minute 1. It comes with the next change after the fetch.
  const std::vector<hal::PngDisplay::Update>& u = display.updates();
  TEST_ASSERT_EQUAL_size_t(1 + 3, u.size());
  for (size_t i = 1; i < u.size(); i++) TEST_ASSERT_TRUE(u[i].mode == hal::Refresh::kPartial);
  slow.duration_ms = 100;
  while (display.updates().size() == 4) clock.advance(std::max<int64_t>(c.step(), 1));
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kFull);

  // KEY1: fetch everything and refresh fully, once, with the new data; a
  // KEY2 during that fetch waits for it.
  const size_t before = display.updates().size();
  slow.duration_ms = 190000;
  slow.on_step = [&](int64_t t) {
    if (t == 300) c.showSystemPage(true);
  };
  c.requestUpdate();
  c.requestFullRefresh();
  c.step();
  TEST_ASSERT_EQUAL_size_t(before + 1, display.updates().size());
  TEST_ASSERT_TRUE(display.updates().back().mode == hal::Refresh::kFull);
}

// A waiting button ends the pass before the next fetch (setButtonWaiting());
// the rest is fetched in the next pass.
void test_controller_ends_the_pass_for_a_waiting_button() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a, b;
  c.addContent(a);
  c.addContent(b);
  bool waiting = false;
  c.setNetworkConnected(true);
  c.setButtonWaiting([&] {
    const bool w = waiting;
    waiting = true;  // a press during the first fetch
    return w;
  });
  TEST_ASSERT_EQUAL_INT64(0, c.step());
  TEST_ASSERT_EQUAL(1, a.calls.size());
  TEST_ASSERT_EQUAL(0, b.calls.size());
  c.setButtonWaiting(nullptr);
  c.step();
  TEST_ASSERT_EQUAL(1, a.calls.size());
  TEST_ASSERT_EQUAL(1, b.calls.size());
}

// A successful but slow fetch is logged with its duration.
void test_controller_logs_a_slow_fetch() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  SlowContent slow(clock, renderer.states);
  slow.duration_ms = core::Content::kDefaultSlowFetchMs + 200;
  c.addContent(slow);
  const uint32_t seq = lastSeq();
  c.setNetworkConnected(true);
  c.step();
  const std::vector<std::string> info = logged(seq);
  TEST_ASSERT_EQUAL(1, info.size());
  TEST_ASSERT_EQUAL_STRING("slow fetch: 5.2 s", info[0].c_str());
}

// A source with its own threshold (the route widget: 15 s) is logged only
// above it.
void test_controller_slow_fetch_threshold_per_source() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  SlowContent slow(clock, renderer.states);
  slow.slow_ms = 15000;
  slow.duration_ms = 9000;
  c.addContent(slow);
  uint32_t seq = lastSeq();
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL(1, slow.started_ms.size());
  TEST_ASSERT_EQUAL(0, logged(seq).size());
  slow.duration_ms = 15200;
  seq = lastSeq();
  c.requestUpdate();
  c.step();
  TEST_ASSERT_EQUAL(2, slow.started_ms.size());
  const std::vector<std::string> info = logged(seq);
  TEST_ASSERT_EQUAL(1, info.size());
  TEST_ASSERT_EQUAL_STRING("slow fetch: 15.2 s", info[0].c_str());
}

// Before the first connection since the start nothing is fetched: no
// failed attempt, no warning, no fault (Befund 2026-11-07: after every
// restart "fetch failed: no network (0.0 s)" for every source). The data
// counts as failing for the screen as before, and the passes do not spin.
// With the connection everything is fetched at once.
void test_controller_fetches_nothing_before_the_first_connection() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  core::faultCounts().reset();
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a, b;
  c.addContent(a);
  c.addContent(b);
  const uint32_t seq = lastSeq();
  for (int i = 0; i < 100; i++) {
    const int64_t wait = c.step();
    TEST_ASSERT_TRUE(wait > 0);
    clock.advance(wait);
  }
  TEST_ASSERT_TRUE(clock.ms >= 60000);
  TEST_ASSERT_EQUAL(0, a.calls.size());
  TEST_ASSERT_EQUAL(0, b.calls.size());
  TEST_ASSERT_EQUAL(0, logged(seq, core::LogLevel::kWarning).size());
  TEST_ASSERT_FALSE(c.sourceReports().empty());
  TEST_ASSERT_EQUAL_UINT32(0, c.sourceReports()[0].failures);
  TEST_ASSERT_EQUAL_UINT32(0, core::faultCounts().sinceStart("test"));
  TEST_ASSERT_EQUAL_UINT32(0, core::faultCounts().sinceStart(core::kWifiFaults));
  TEST_ASSERT_FALSE(c.state().contents.empty());
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kNoData);  // as before

  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL(1, a.calls.size());
  TEST_ASSERT_EQUAL(1, b.calls.size());
  TEST_ASSERT_TRUE(c.state().contents[0].state == DataState::kFresh);
}

// A connection lost later is handled as before: "fetch failed: no network"
// once, a Wi-Fi drop, and one fail per source however often it is retried
// (a fail is a series of failed attempts), "works again" after it.
void test_controller_counts_drops_and_failures_after_the_first_connection() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  core::faultCounts().reset();
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  const uint32_t seq = lastSeq();
  a.succeed = false;
  c.setNetworkConnected(false);
  while (clock.ms < 120000) clock.advance(std::max<int64_t>(c.step(), 1));
  const std::vector<std::string> w = logged(seq, core::LogLevel::kWarning);
  TEST_ASSERT_EQUAL_size_t(1, w.size());
  TEST_ASSERT_EQUAL_STRING("fetch failed: no network (0.0 s)", w[0].c_str());
  TEST_ASSERT_FALSE(c.state().network_connected);  // after the grace period
  TEST_ASSERT_FALSE(c.sourceReports().empty());
  TEST_ASSERT_TRUE(c.sourceReports()[0].failures >= 4);  // attempts (10, 20, 40, 60 s ...)
  TEST_ASSERT_EQUAL_UINT32(1, core::faultCounts().sinceStart(core::kWifiFaults));
  TEST_ASSERT_EQUAL_UINT32(1, core::faultCounts().sinceStart("test"));

  // Works again, then fails once more: a second fail.
  a.succeed = true;
  c.setNetworkConnected(true);
  c.step();
  TEST_ASSERT_EQUAL_UINT32(0, c.sourceReports()[0].failures_in_row);
  TEST_ASSERT_EQUAL_STRING_LEN("works again after", logged(seq).back().c_str(), 17);
  a.succeed = false;
  while (clock.ms < 200000) clock.advance(std::max<int64_t>(c.step(), 1));
  core::SystemReport report;
  report.sources = c.sourceReports();
  core::addFaultCounts(report, clock.wallTime());
  TEST_ASSERT_EQUAL_UINT32(1, report.wifi_drops);
  TEST_ASSERT_EQUAL_UINT32(1, report.wifi_drops_24h);
  TEST_ASSERT_FALSE(report.sources.empty());
  TEST_ASSERT_EQUAL_UINT32(2, report.sources[0].fails);
  TEST_ASSERT_EQUAL_UINT32(2, report.sources[0].fails_24h);
}

// --- Phases, refreshes, pause, late data -------------------------------------

void test_controller_logs_phases_and_refreshes_every_hour() {
  FakeClock clock;
  core::setLogClock([&] { return clock.ms; }, [&] { return clock.wallTime(); });
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  a.times.dns_ms = 120;
  a.times.connect_ms = 1250;
  a.times.read_ms = 300;
  c.addContent(a);
  c.setNetworkConnected(true);
  const uint32_t seq = lastSeq();
  while (clock.ms < core::DisplayController::kLogSummaryMs + 1000) {
    clock.advance(std::max<int64_t>(c.step(), 1));
  }
  const std::vector<std::string> i = logged(seq);
  TEST_ASSERT_EQUAL_size_t(2, i.size());
  TEST_ASSERT_EQUAL_STRING("max dns 0.1, conn 1.2, read 0.3, rest 0.0 s", i[1].c_str());
  const std::vector<std::string> d = loggedIn(seq, "display");
  TEST_ASSERT_EQUAL_size_t(1, d.size());
  TEST_ASSERT_EQUAL_STRING_LEN("last hour: ", d[0].c_str(), 11);
  core::setLogClock(nullptr, nullptr);
}

void test_controller_pauses_a_source_after_too_many_requests() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();
  a.succeed = false;
  a.pause_s = 1800;
  while (clock.ms < 25 * 60 * 1000) clock.advance(std::max<int64_t>(c.step(), 1));
  TEST_ASSERT_EQUAL_size_t(2, a.calls.size());  // the success, the 429, then quiet
  while (clock.ms < 32 * 60 * 1000) clock.advance(std::max<int64_t>(c.step(), 1));
  TEST_ASSERT_TRUE(a.calls.size() > 2);
}

void test_controller_draws_late_data_at_once() {
  FakeClock clock;
  hal::PngDisplay display(16, 8);
  FakeRenderer renderer;
  core::DisplayController c(clock, display, renderer, 60);
  FakeContent a;
  a.sched = core::Schedule{60, 40, 10};  // like the departures: at second 40
  a.at_once = false;
  c.addContent(a);
  c.setNetworkConnected(true);
  c.step();  // first data at 20:00:00: drawn
  clock.ms = 2000;
  c.step();  // the redraw of the minute at second 1
  clock.ms = 10000;
  // 20:00:10: KEY1 (or a fetch held up behind another): the minute of its
  // slot is over, so the data is drawn now, not 51 s later.
  c.requestUpdate();
  const size_t states = renderer.states.size();
  c.step();
  TEST_ASSERT_EQUAL_size_t(2, a.calls.size());
  TEST_ASSERT_TRUE(renderer.states.size() > states);
  // At its own second the new data waits for the minute.
  clock.ms = 40000;
  const size_t before = renderer.states.size();
  c.step();
  TEST_ASSERT_EQUAL_size_t(3, a.calls.size());
  TEST_ASSERT_EQUAL_size_t(before, renderer.states.size());
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_freshness_bridges_short_failures);
  RUN_TEST(test_freshness_without_data);
  RUN_TEST(test_region_differs_checks_only_the_region);
  RUN_TEST(test_planner_full_first_then_partial_then_full_after_interval);
  RUN_TEST(test_controller_first_step_fetches_and_shows_full);
  RUN_TEST(test_controller_waits_until_second_1_and_skips_unchanged_frames);
  RUN_TEST(test_controller_bridges_failures_then_shows_age);
  RUN_TEST(test_controller_not_set_up_is_never_fetched);
  RUN_TEST(test_controller_one_failing_content_does_not_stop_others);
  RUN_TEST(test_controller_redraws_on_network_change_and_request);
  RUN_TEST(test_controller_shows_a_lost_connection_after_the_grace_period);
  RUN_TEST(test_controller_counts_the_grace_period_from_the_start);
  RUN_TEST(test_controller_start_screen_waits_for_the_network_and_first_results);
  RUN_TEST(test_controller_start_screen_ends_with_a_wifi_notice);
  RUN_TEST(test_controller_start_screen_ends_at_its_time_limit);
  RUN_TEST(test_controller_without_wall_clock_uses_plain_intervals);
  RUN_TEST(test_controller_logs_failures_once_and_the_recovery);
  RUN_TEST(test_controller_logs_retry_after);
  RUN_TEST(test_controller_reports_only_fetching_sources);
  RUN_TEST(test_controller_reports_size_and_next_fetch);
  RUN_TEST(test_controller_logs_a_summary_every_hour);
  RUN_TEST(test_controller_logs_phases_and_refreshes_every_hour);
  RUN_TEST(test_controller_pauses_a_source_after_too_many_requests);
  RUN_TEST(test_controller_draws_late_data_at_once);
  RUN_TEST(test_controller_system_page_closes_after_two_minutes);
  RUN_TEST(test_controller_draws_in_the_checkpoints_of_a_long_fetch);
  RUN_TEST(test_controller_checkpoints_leave_full_refreshes_to_the_end);
  RUN_TEST(test_controller_ends_the_pass_for_a_waiting_button);
  RUN_TEST(test_controller_logs_a_slow_fetch);
  RUN_TEST(test_controller_slow_fetch_threshold_per_source);
  RUN_TEST(test_controller_fetches_nothing_before_the_first_connection);
  RUN_TEST(test_controller_counts_drops_and_failures_after_the_first_connection);
  return UNITY_END();
}
