#include "core/scheduler.h"

#include <algorithm>

namespace core {

namespace {

bool dayIn(const TimeWindow& w, int weekday) { return (w.days >> weekday) & 1; }

}  // namespace

bool inWindow(const TimeWindow& window, int64_t wall_s) {
  if (window.always() || !isValidUnixTime(wall_s)) return true;
  LocalTime t;
  if (!toLocalTime(wall_s, t)) return true;
  const int minute = t.hour * 60 + t.minute;
  return dayIn(window, t.weekday) && minute >= window.from_min && minute < window.to_min;
}

int64_t nextInWindow(const TimeWindow& window, int64_t wall_s) {
  if (window.always() || !isValidUnixTime(wall_s) || (window.days & 0x7F) == 0 ||
      window.from_min >= window.to_min) {
    return wall_s;
  }
  int64_t t_s = wall_s;
  // Each step jumps to the next start of the window (today or the next day);
  // a week has at most 8 such steps, a few more cover daylight saving.
  for (int step = 0; step < 16; step++) {
    LocalTime t;
    if (!toLocalTime(t_s, t)) return wall_s;
    const int minute = t.hour * 60 + t.minute;
    if (dayIn(window, t.weekday) && minute >= window.from_min && minute < window.to_min) {
      // A jump of whole days lands an hour late on the day clocks go
      // forward (23 hours): go back to the start of the window if that time
      // exists on the same day.
      if (step > 0 && minute > window.from_min) {
        const int64_t earlier = t_s - static_cast<int64_t>(minute - window.from_min) * 60;
        LocalTime e;
        if (toLocalTime(earlier, e) && e.weekday == t.weekday &&
            e.hour * 60 + e.minute == window.from_min) {
          return earlier;
        }
      }
      return t_s;
    }
    int64_t ahead_min = (dayIn(window, t.weekday) && minute < window.from_min)
                            ? window.from_min - minute
                            : 1440 - minute + window.from_min;
    t_s += ahead_min * 60 - t.second;
  }
  return wall_s;
}

Scheduler::TaskId Scheduler::add(const Schedule& schedule) {
  Task task;
  task.schedule = schedule;
  if (task.schedule.interval_s == 0) task.schedule.interval_s = 1;
  if (task.schedule.offset_s >= static_cast<int32_t>(task.schedule.interval_s)) {
    task.schedule.offset_s %= static_cast<int32_t>(task.schedule.interval_s);
  }
  tasks_.push_back(task);
  return size() - 1;
}

bool Scheduler::isDue(TaskId id, int64_t now_ms) const {
  if (!valid(id)) return false;
  const Task& t = tasks_[id];
  return t.due_now || now_ms >= t.next_due_ms;
}

std::vector<Scheduler::TaskId> Scheduler::due(int64_t now_ms) const {
  std::vector<TaskId> result;
  for (TaskId id = 0; id < size(); id++) {
    if (isDue(id, now_ms)) result.push_back(id);
  }
  // The shortest interval first (e.g. the departures before a calendar).
  std::stable_sort(result.begin(), result.end(), [this](TaskId a, TaskId b) {
    return tasks_[a].schedule.interval_s < tasks_[b].schedule.interval_s;
  });
  return result;
}

int64_t Scheduler::nextSlotMs(const Task& task, int64_t now_ms, int64_t wall_s) const {
  const int64_t interval = task.schedule.interval_s;
  if (wall_s < kMinValidWallTime) return now_ms + interval * 1000;
  if (task.schedule.offset_s < 0) {
    const TimeWindow& window = task.schedule.window;
    const int64_t slot = wall_s + interval;
    const bool closing = task.schedule.after_window && inWindow(window, wall_s);
    const int64_t open = window.always() || closing ? slot : nextInWindow(window, slot);
    return now_ms + (open - wall_s) * 1000;
  }
  // Next wall-clock slot strictly after wall_s. wall_s is truncated to whole
  // seconds, so the computed delay errs on the late side, never early.
  const int64_t offset = task.schedule.offset_s;
  int64_t slot = ((wall_s - offset) / interval + 1) * interval + offset;
  const TimeWindow& window = task.schedule.window;
  if (!window.always()) {
    const int64_t open = nextInWindow(window, slot);
    const bool closing = task.schedule.after_window && inWindow(window, wall_s);
    if (open != slot && !closing) slot = open + offset % 60;
  }
  return now_ms + (slot - wall_s) * 1000;
}

void Scheduler::markSuccess(TaskId id, int64_t now_ms, int64_t wall_s) {
  if (!valid(id)) return;
  Task& t = tasks_[id];
  t.succeeded = true;
  t.last_success_ms = now_ms;
  t.failures = 0;
  t.retry_level = 0;
  t.due_now = false;
  t.next_due_ms = nextSlotMs(t, now_ms, wall_s);
}

void Scheduler::markFailure(TaskId id, int64_t now_ms, int64_t wall_s, uint32_t pause_s) {
  if (!valid(id)) return;
  Task& t = tasks_[id];
  t.failures++;
  t.due_now = false;
  if (pause_s > 0) {
    t.next_due_ms = now_ms + static_cast<int64_t>(pause_s) * 1000;
    return;
  }
  const int64_t next_slot = nextSlotMs(t, now_ms, wall_s);
  // Outside the window (a fetch at the start or on KEY1) no retries: the
  // next try is the opening of the window.
  if (!inWindow(t.schedule.window, wall_s + t.schedule.retry_s)) {
    t.next_due_ms = next_slot;
    return;
  }
  // The delay doubles with every failure in a row; the next regular slot
  // caps it.
  const int64_t retry_ms = (static_cast<int64_t>(t.schedule.retry_s) * 1000) << t.retry_level;
  if (t.retry_level < kMaxRetryLevel) t.retry_level++;
  t.next_due_ms = std::min(now_ms + retry_ms, next_slot);
}

void Scheduler::requestNow(TaskId id) {
  if (!valid(id)) return;
  tasks_[id].due_now = true;
  tasks_[id].retry_level = 0;  // e.g. KEY1 or a new connection: short retries again
}

int64_t Scheduler::msUntilNextDue(int64_t now_ms) const {
  if (tasks_.empty()) return -1;
  int64_t wait = INT64_MAX;
  for (const Task& t : tasks_) {
    if (t.due_now) return 0;
    wait = std::min(wait, t.next_due_ms - now_ms);
  }
  return std::max<int64_t>(wait, 0);
}

int64_t Scheduler::msUntilDue(TaskId id, int64_t now_ms) const {
  if (!valid(id) || tasks_[id].due_now) return 0;
  return std::max<int64_t>(tasks_[id].next_due_ms - now_ms, 0);
}

bool Scheduler::hasSucceeded(TaskId id) const { return valid(id) && tasks_[id].succeeded; }

int64_t Scheduler::msSinceSuccess(TaskId id, int64_t now_ms) const {
  if (!hasSucceeded(id)) return -1;
  return now_ms - tasks_[id].last_success_ms;
}

uint32_t Scheduler::failures(TaskId id) const { return valid(id) ? tasks_[id].failures : 0; }

}  // namespace core
