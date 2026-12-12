#include "core/fetch_checkpoint.h"

#include <mutex>
#include <utility>

namespace core {

namespace {

// Set in setup(), read in the fetches of every task (the settings page has
// its own task, already running then).
std::mutex checkpoint_mutex;
std::function<uint32_t()> checkpoint_fn;
// Per task: a request of the settings page must not count the checkpoints
// of the main loop, nor keep them from running.
thread_local bool running = false;
thread_local uint32_t held_ms = 0;

}  // namespace

void setFetchCheckpoint(std::function<uint32_t()> checkpoint) {
  std::lock_guard<std::mutex> lock(checkpoint_mutex);
  checkpoint_fn = std::move(checkpoint);
  running = false;  // e.g. after a failed test left one
}

void fetchCheckpoint() {
  std::function<uint32_t()> fn;
  {
    std::lock_guard<std::mutex> lock(checkpoint_mutex);
    fn = checkpoint_fn;
  }
  if (!fn || running) return;
  running = true;
  held_ms += fn();
  running = false;
}

uint32_t fetchHeldMs() { return held_ms; }

}  // namespace core
