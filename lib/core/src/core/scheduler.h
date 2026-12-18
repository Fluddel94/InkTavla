#pragma once

#include <cstdint>
#include <vector>

#include "core/time.h"

namespace core {

// Days and hours in which a task runs (local time, core/time.h), e.g.
// Monday to Friday 6:00-9:30 for the route widget. The
// default covers the whole week.
struct TimeWindow {
  uint8_t days = 0x7F;    // bit 0 = Sunday .. bit 6 = Saturday
  int16_t from_min = 0;   // minutes after midnight, inclusive
  int16_t to_min = 1440;  // exclusive; from_min < to_min (no window over midnight)

  bool always() const { return days == 0x7F && from_min <= 0 && to_min >= 1440; }
};

// True if the local time of wall_s lies in the window. Always true without a
// valid wall clock (before NTP), so a task never waits for the clock.
bool inWindow(const TimeWindow& window, int64_t wall_s);

// Earliest time >= wall_s in the window (wall_s itself if it is inside), in
// Unix seconds; wall_s if the window has no day or no valid wall clock.
int64_t nextInWindow(const TimeWindow& window, int64_t wall_s);

// When a task (e.g. a widget's data fetch) needs to run.
struct Schedule {
  // Regular interval in seconds (> 0).
  uint32_t interval_s = 60;

  // Alignment to the wall clock: if >= 0, the task is due at the wall-clock
  // times t (UTC seconds) with (t - offset_s) % interval_s == 0, e.g.
  // interval 60 and offset 1 = second 1 of every minute. -1 = no alignment,
  // the interval counts from the last attempt. Without a valid wall clock
  // (before NTP) aligned tasks fall back to plain intervals.
  int32_t offset_s = -1;

  // Delay before another attempt after a failure, in seconds. It doubles
  // with every further failure in a row (10, 20, 40 ... s), and a retry
  // never comes later than the next regular slot.
  uint32_t retry_s = 10;
  // Spread of the alignment (principle 13, fair use of free APIs): the
  // display controller moves offset_s by a random 0..spread_s seconds,
  // chosen once per start (DisplayController::addContent), so not all
  // devices ask a service in the same second. Only with offset_s >= 0.
  uint32_t spread_s = 0;
  // Regular slots only inside this window: a slot outside moves to the next
  // start of the window (plus the seconds of offset_s within the minute, so
  // the spread is kept). A task added or requested now (start, KEY1) still
  // runs at once, also outside; a failure outside is not retried before the
  // window opens.
  TimeWindow window;
  // One more regular slot right after the window closes (the first slot
  // outside it after an attempt inside), then on to the next opening. For
  // the route without traffic.
  bool after_window = false;
};

// Due-based scheduler.
//
// The scheduler only decides *when* tasks are due; it never runs anything
// itself and has no clock of its own. The caller passes the monotonic time
// (milliseconds since boot) and the wall-clock time (Unix seconds, 0 if not
// known yet), runs the due tasks and reports the result. This keeps the
// logic testable on the PC and allows deep sleep later: the time until the
// next due task is the sleep duration.
class Scheduler {
 public:
  using TaskId = int;

  // Adds a task; it is due immediately. Returns its ID (0, 1, ...).
  TaskId add(const Schedule& schedule);

  int size() const { return static_cast<int>(tasks_.size()); }

  // Tasks due at this time, the shortest interval first (equal intervals in
  // the order they were added). A due time that has passed counts as due
  // (>=), so a missed slot is caught up once.
  std::vector<TaskId> due(int64_t now_ms) const;
  bool isDue(TaskId id, int64_t now_ms) const;

  // Reports the result of a run and schedules the next one.
  void markSuccess(TaskId id, int64_t now_ms, int64_t wall_s);
  // pause_s > 0: no attempt for that long (e.g. HTTP 429, too many
  // requests), instead of the growing retry delay.
  void markFailure(TaskId id, int64_t now_ms, int64_t wall_s, uint32_t pause_s = 0);

  // Makes a task due immediately (e.g. manual refresh with a button) and
  // starts the retry delay from retry_s again.
  void requestNow(TaskId id);

  // The schedule as added (offset_s with the spread already applied).
  const Schedule& schedule(TaskId id) const { return tasks_[id].schedule; }

  // Milliseconds until the next task is due, 0 if one is due already,
  // -1 if there are no tasks.
  int64_t msUntilNextDue(int64_t now_ms) const;
  // Milliseconds until this task is due, 0 if it is due already.
  int64_t msUntilDue(TaskId id, int64_t now_ms) const;

  // Status for age hints ("as of 14:32").
  bool hasSucceeded(TaskId id) const;
  // Milliseconds since the last success, -1 if there was none.
  int64_t msSinceSuccess(TaskId id, int64_t now_ms) const;
  // Failures since the last success.
  uint32_t failures(TaskId id) const;

 private:
  struct Task {
    Schedule schedule;
    int64_t next_due_ms = 0;
    int64_t last_success_ms = 0;
    bool succeeded = false;
    bool due_now = true;  // added or requested: due regardless of time
    uint32_t failures = 0;
    uint8_t retry_level = 0;  // retry delay = retry_s << retry_level
  };
  static constexpr uint8_t kMaxRetryLevel = 16;

  bool valid(TaskId id) const { return id >= 0 && id < size(); }
  // Monotonic time of the next regular slot after now.
  int64_t nextSlotMs(const Task& task, int64_t now_ms, int64_t wall_s) const;

  std::vector<Task> tasks_;
};

}  // namespace core
