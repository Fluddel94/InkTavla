// Unit tests for the due-based scheduler (core/scheduler.h).

#include <unity.h>

#include <vector>

#include "core/scheduler.h"
#include "core/time.h"

using core::Schedule;
using core::Scheduler;

namespace {

constexpr int64_t kWall = 1792440000;  // 2026-10-19 20:00:00 UTC (second 0)

std::vector<int> ids(const std::vector<Scheduler::TaskId>& due) {
  return std::vector<int>(due.begin(), due.end());
}

Schedule everyMinuteAtSecond1() {
  Schedule s;
  s.interval_s = 60;
  s.offset_s = 1;
  return s;
}

}  // namespace

void setUp() { core::setTimeZone(core::kDefaultTimeZone); }
void tearDown() {}

void test_new_tasks_are_due_immediately_in_order() {
  Scheduler s;
  s.add(Schedule{});
  s.add(Schedule{});
  TEST_ASSERT_EQUAL_INT(2, static_cast<int>(s.due(0).size()));
  TEST_ASSERT_EQUAL_INT(0, s.due(0)[0]);
  TEST_ASSERT_EQUAL_INT(1, s.due(0)[1]);
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 0);
}

void test_plain_interval_counts_from_last_run() {
  Scheduler s;
  Schedule weather;
  weather.interval_s = 1800;
  const auto id = s.add(weather);
  s.markSuccess(id, 5000, kWall);
  TEST_ASSERT_TRUE(s.due(5000 + 1799999).empty());
  TEST_ASSERT_EQUAL_INT(1, static_cast<int>(s.due(5000 + 1800000).size()));
  TEST_ASSERT_TRUE(s.msUntilNextDue(5000) == 1800000);
}

void test_aligned_task_is_due_at_second_1_of_the_next_minute() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  // Success at 20:00:05 -> next slot 20:01:01, i.e. 56 s later.
  s.markSuccess(id, 100000, kWall + 5);
  TEST_ASSERT_TRUE(s.msUntilNextDue(100000) == 56000);
  TEST_ASSERT_TRUE(s.due(100000 + 55999).empty());
  TEST_ASSERT_FALSE(s.due(100000 + 56000).empty());
}

void test_aligned_task_success_exactly_on_slot_goes_to_next_slot() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markSuccess(id, 0, kWall + 1);  // 20:00:01
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 60000);
}

void test_aligned_task_without_wall_clock_uses_plain_interval() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markSuccess(id, 0, 0);  // without clock: plain interval  // no NTP time yet
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 60000);
  s.markSuccess(id, 0, 1000);  // implausible time (1970)
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 60000);
}

void test_missed_slot_is_caught_up_once() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markSuccess(id, 0, kWall + 5);  // due at 56 s
  // The device was busy for 3 minutes: due once, not three times.
  TEST_ASSERT_EQUAL_INT(1, static_cast<int>(s.due(236000).size()));
  s.markSuccess(id, 236000, kWall + 241);  // 20:04:01 -> 20:05:01
  TEST_ASSERT_TRUE(s.msUntilNextDue(236000) == 60000);
}

void test_failure_retries_after_retry_delay() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markFailure(id, 0, kWall + 1);
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 10000);
  TEST_ASSERT_EQUAL_UINT32(1, s.failures(id));
  s.markFailure(id, 10000, kWall + 11);
  TEST_ASSERT_EQUAL_UINT32(2, s.failures(id));
  s.markSuccess(id, 20000, kWall + 21);
  TEST_ASSERT_EQUAL_UINT32(0, s.failures(id));
}

void test_retry_never_later_than_next_regular_slot() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markFailure(id, 0, kWall + 55);  // next slot 20:01:01 is 6 s away
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 6000);
}

void test_request_now_makes_task_due() {
  Scheduler s;
  Schedule calendar;
  calendar.interval_s = 900;
  const auto a = s.add(calendar);
  const auto b = s.add(calendar);
  s.markSuccess(a, 0, kWall);
  s.markSuccess(b, 0, kWall);
  TEST_ASSERT_TRUE(s.due(1000).empty());
  s.requestNow(b);
  const std::vector<int> due = ids(s.due(1000));
  TEST_ASSERT_EQUAL_INT(1, static_cast<int>(due.size()));
  TEST_ASSERT_EQUAL_INT(b, due[0]);
  TEST_ASSERT_TRUE(s.msUntilNextDue(1000) == 0);
}

void test_next_due_is_the_earliest_task() {
  Scheduler s;
  Schedule slow;
  slow.interval_s = 1800;
  const auto weather = s.add(slow);
  const auto mvg = s.add(everyMinuteAtSecond1());
  s.markSuccess(weather, 0, kWall);
  s.markSuccess(mvg, 0, kWall + 30);
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == 31000);
  TEST_ASSERT_TRUE(s.msUntilNextDue(40000) == 0);  // overdue
}

void test_age_of_last_success() {
  Scheduler s;
  const auto id = s.add(Schedule{});
  TEST_ASSERT_FALSE(s.hasSucceeded(id));
  TEST_ASSERT_TRUE(s.msSinceSuccess(id, 1000) == -1);
  s.markSuccess(id, 1000, kWall);
  s.markFailure(id, 61000, kWall + 60);
  TEST_ASSERT_TRUE(s.hasSucceeded(id));
  TEST_ASSERT_TRUE(s.msSinceSuccess(id, 71000) == 70000);
}

void test_empty_scheduler_and_invalid_ids() {
  Scheduler s;
  TEST_ASSERT_TRUE(s.msUntilNextDue(0) == -1);
  s.markSuccess(3, 0, kWall);  // ignored
  s.requestNow(-1);            // ignored
  TEST_ASSERT_EQUAL_UINT32(0, s.failures(7));
  TEST_ASSERT_FALSE(s.hasSucceeded(7));
}

// --- Time window (R0, 2026-12-04) -------------------------------------------
// kWall = Monday 2026-10-19 22:00 CEST. Window Monday to Friday 6:00-9:30.
namespace {

core::TimeWindow commuteWindow() {
  core::TimeWindow w;
  w.days = 0x3E;  // Monday .. Friday
  w.from_min = 6 * 60;
  w.to_min = 9 * 60 + 30;
  return w;
}

Schedule every2MinutesInWindow(int32_t offset) {
  Schedule s;
  s.interval_s = 120;
  s.offset_s = offset;
  s.window = commuteWindow();
  return s;
}

constexpr int64_t kTuesday0600 = 1792468800;  // 2026-10-20 04:00 UTC
constexpr int64_t kHour = 3600;

}  // namespace

void test_window_contains_local_time() {
  const core::TimeWindow w = commuteWindow();
  TEST_ASSERT_FALSE(core::inWindow(w, kWall));                               // Monday 22:00
  TEST_ASSERT_TRUE(core::inWindow(w, kTuesday0600));                         // Tuesday 6:00
  TEST_ASSERT_TRUE(core::inWindow(w, kTuesday0600 + 3 * kHour + 29 * 60));   // 9:29
  TEST_ASSERT_FALSE(core::inWindow(w, kTuesday0600 + 3 * kHour + 30 * 60));  // 9:30
  TEST_ASSERT_FALSE(core::inWindow(w, kTuesday0600 - 60));                   // 5:59
  TEST_ASSERT_TRUE(core::inWindow(w, 0));                                    // no clock yet
  TEST_ASSERT_TRUE(core::inWindow(core::TimeWindow{}, kWall));               // always
}

void test_next_in_window_jumps_to_next_opening() {
  const core::TimeWindow w = commuteWindow();
  TEST_ASSERT_EQUAL_INT64(kTuesday0600, core::nextInWindow(w, kWall));
  TEST_ASSERT_EQUAL_INT64(kTuesday0600 + 600, core::nextInWindow(w, kTuesday0600 + 600));
  // Friday 9:30 -> Monday 6:00 (Friday 2026-10-23, Monday 2026-10-26 after
  // the change to winter time on Sunday: 6:00 CET = 5:00 UTC).
  const int64_t friday_0930 = kTuesday0600 + 3 * 24 * kHour + 3 * kHour + 30 * 60;
  const int64_t monday_0600 = 1792990800;  // 2026-10-26 05:00 UTC
  TEST_ASSERT_EQUAL_INT64(monday_0600, core::nextInWindow(w, friday_0930));
  core::TimeWindow none;
  none.days = 0;
  TEST_ASSERT_EQUAL_INT64(kWall, core::nextInWindow(none, kWall));
}

void test_slot_outside_window_moves_to_opening_with_spread() {
  Scheduler s;
  const auto id = s.add(every2MinutesInWindow(37));
  s.markSuccess(id, 0, kWall);  // Monday 22:00: next is Tuesday 6:00:37
  TEST_ASSERT_EQUAL_INT64((kTuesday0600 + 37 - kWall) * 1000, s.msUntilNextDue(0));
  // Inside the window every 2 minutes.
  const int64_t now = (kTuesday0600 + 37 - kWall) * 1000;
  s.markSuccess(id, now, kTuesday0600 + 37);
  TEST_ASSERT_EQUAL_INT64(120000, s.msUntilNextDue(now));
}

void test_last_slot_of_window_then_next_day() {
  Scheduler s;
  const auto id = s.add(every2MinutesInWindow(0));
  const int64_t at_0928 = kTuesday0600 + 3 * kHour + 28 * 60;
  s.markSuccess(id, 0, at_0928);  // 9:30 is outside: Wednesday 6:00
  TEST_ASSERT_EQUAL_INT64((kTuesday0600 + 24 * kHour - at_0928) * 1000, s.msUntilNextDue(0));
}

void test_failure_outside_window_waits_for_opening() {
  Scheduler s;
  const auto id = s.add(every2MinutesInWindow(0));
  s.markFailure(id, 0, kWall);  // fetch at the start, at night
  TEST_ASSERT_EQUAL_INT64((kTuesday0600 - kWall) * 1000, s.msUntilNextDue(0));
  // Inside the window the normal retry.
  s.markFailure(id, 0, kTuesday0600 + 60);
  TEST_ASSERT_EQUAL_INT64(10000, s.msUntilNextDue(0));
}

void test_plain_interval_respects_window() {
  Schedule sch = every2MinutesInWindow(-1);
  Scheduler s;
  const auto id = s.add(sch);
  s.markSuccess(id, 0, kWall);
  TEST_ASSERT_EQUAL_INT64((kTuesday0600 - kWall) * 1000, s.msUntilNextDue(0));
  s.markSuccess(id, 0, 0);  // without clock: plain interval
  TEST_ASSERT_EQUAL_INT64(120000, s.msUntilNextDue(0));
}

// --- Growing retry delay, pause, order (AP1, 2026-12-08) --------------------

void test_retry_delay_doubles_up_to_the_next_slot() {
  Scheduler s;
  Schedule calendar;
  calendar.interval_s = 900;
  calendar.offset_s = 2;
  calendar.retry_s = 60;
  const auto id = s.add(calendar);
  // 20:00:05: 60, 120, 240 s, then 480 s would pass the regular slot
  // 20:15:02, so that comes first; after it 960 s pass 20:30:02.
  int64_t now = 0;
  int64_t wall = kWall + 5;
  for (int64_t expected : {60000, 120000, 240000, 477000, 900000}) {
    s.markFailure(id, now, wall);
    TEST_ASSERT_EQUAL_INT64(expected, s.msUntilNextDue(now));
    now += expected;
    wall += expected / 1000;
  }
  // A success starts the delay from retry_s again.
  s.markSuccess(id, now, wall);
  s.markFailure(id, now, wall);
  TEST_ASSERT_EQUAL_INT64(60000, s.msUntilNextDue(now));
}

void test_request_now_resets_the_retry_delay() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markFailure(id, 0, kWall + 5);  // 10 s
  s.markFailure(id, 0, kWall + 5);  // 20 s
  TEST_ASSERT_EQUAL_INT64(20000, s.msUntilNextDue(0));
  s.requestNow(id);  // e.g. KEY1 or a new connection
  s.markFailure(id, 0, kWall + 5);
  TEST_ASSERT_EQUAL_INT64(10000, s.msUntilNextDue(0));
}

void test_pause_after_too_many_requests() {
  Scheduler s;
  const auto id = s.add(everyMinuteAtSecond1());
  s.markFailure(id, 1000, kWall + 5, 1800);
  TEST_ASSERT_EQUAL_INT64(1800000, s.msUntilNextDue(1000));
  TEST_ASSERT_TRUE(s.due(1000 + 1799999).empty());
}

void test_due_tasks_shortest_interval_first() {
  Scheduler s;
  Schedule calendar;
  calendar.interval_s = 900;
  Schedule weather;
  weather.interval_s = 1800;
  s.add(weather);
  s.add(calendar);
  s.add(everyMinuteAtSecond1());
  s.add(everyMinuteAtSecond1());
  TEST_ASSERT_TRUE((std::vector<int>{2, 3, 1, 0}) == ids(s.due(0)));
}

// --- Daylight saving time in the window (G6/T5, AP1) -------------------------
namespace {

core::TimeWindow weekendWindow(int from_min, int to_min) {
  core::TimeWindow w;
  w.days = 0x41;  // Saturday and Sunday
  w.from_min = static_cast<int16_t>(from_min);
  w.to_min = static_cast<int16_t>(to_min);
  return w;
}

constexpr int64_t kSat20270327_1000 = 1806138000;  // CET; clocks go forward on Sunday
constexpr int64_t kSun20270328_0600 = 1806206400;  // CEST
constexpr int64_t kSun20270328_0330 = 1806197400;  // CEST, first minute after 2:30 CET
constexpr int64_t kSat20270327_2359 = 1806188340;
constexpr int64_t kSun20270328_2000 = 1806256800;
constexpr int64_t kSat20261024_1000 = 1792828800;  // CEST; clocks go back on Sunday
constexpr int64_t kSun20261025_0200 = 1792886400;  // CEST, the first 2:00

}  // namespace

void test_window_start_on_the_day_clocks_go_forward() {
  TEST_ASSERT_EQUAL_INT64(kSun20270328_0600, core::nextInWindow(weekendWindow(360, 570),
                                                                kSat20270327_1000 + 4 * kHour));
}

void test_window_start_in_the_skipped_hour() {
  // 2:30 does not exist on that Sunday: the window opens at 3:30 CEST.
  TEST_ASSERT_EQUAL_INT64(kSun20270328_0330, core::nextInWindow(weekendWindow(150, 240),
                                                                kSat20270327_1000 + 7 * kHour));
}

void test_window_up_to_midnight() {
  const core::TimeWindow w = weekendWindow(20 * 60, 1440);
  TEST_ASSERT_TRUE(core::inWindow(w, kSat20270327_2359));
  TEST_ASSERT_EQUAL_INT64(kSat20270327_2359, core::nextInWindow(w, kSat20270327_2359));
  TEST_ASSERT_EQUAL_INT64(kSun20270328_2000, core::nextInWindow(w, kSat20270327_2359 + 60));
}

void test_window_start_on_the_day_clocks_go_back() {
  TEST_ASSERT_EQUAL_INT64(kSun20261025_0200,
                          core::nextInWindow(weekendWindow(120, 180), kSat20261024_1000));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_new_tasks_are_due_immediately_in_order);
  RUN_TEST(test_plain_interval_counts_from_last_run);
  RUN_TEST(test_aligned_task_is_due_at_second_1_of_the_next_minute);
  RUN_TEST(test_aligned_task_success_exactly_on_slot_goes_to_next_slot);
  RUN_TEST(test_aligned_task_without_wall_clock_uses_plain_interval);
  RUN_TEST(test_missed_slot_is_caught_up_once);
  RUN_TEST(test_failure_retries_after_retry_delay);
  RUN_TEST(test_retry_never_later_than_next_regular_slot);
  RUN_TEST(test_request_now_makes_task_due);
  RUN_TEST(test_next_due_is_the_earliest_task);
  RUN_TEST(test_age_of_last_success);
  RUN_TEST(test_empty_scheduler_and_invalid_ids);
  RUN_TEST(test_window_contains_local_time);
  RUN_TEST(test_next_in_window_jumps_to_next_opening);
  RUN_TEST(test_slot_outside_window_moves_to_opening_with_spread);
  RUN_TEST(test_last_slot_of_window_then_next_day);
  RUN_TEST(test_failure_outside_window_waits_for_opening);
  RUN_TEST(test_plain_interval_respects_window);
  RUN_TEST(test_retry_delay_doubles_up_to_the_next_slot);
  RUN_TEST(test_request_now_resets_the_retry_delay);
  RUN_TEST(test_pause_after_too_many_requests);
  RUN_TEST(test_due_tasks_shortest_interval_first);
  RUN_TEST(test_window_start_on_the_day_clocks_go_forward);
  RUN_TEST(test_window_start_in_the_skipped_hour);
  RUN_TEST(test_window_up_to_midnight);
  RUN_TEST(test_window_start_on_the_day_clocks_go_back);
  return UNITY_END();
}
