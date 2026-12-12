#pragma once

// Checkpoints in a running fetch, so the clock and the buttons do not wait
// for it (concept A+, AP2).
//
// The main loop runs the fetches of the data sources one after the other;
// a download takes up to several seconds (the calendar), a failing one up
// to the timeouts of core/http.h. Long work inside a fetch calls
// fetchCheckpoint(): the HTTPS body reader of core/http.cpp while it reads
// (every block and every 50 ms of waiting) and long calculations of a
// widget (the expansion of calendar series). The checkpoint set by the
// device (src/main.cpp) feeds the watchdog, runs KEY2/KEY3 and has the
// display controller draw a due minute or a page asked for by a button
// (DisplayController::checkpoint()); then the fetch goes on. Nothing is
// stopped: what is drawn meanwhile is the old data, because a widget changes
// its visible data only at the end of fetch() (widgets/widget.h).
//
// The time spent in checkpoints is left out of the waits and limits of a
// request (core/body_reader.h) and of the durations in the system log and on
// the system page (fetchHeldMs()).
//
// Not covered: the name lookup, the connection and the TLS handshake inside
// the network library, and the wait for the headers of the answer (together
// normally well under 2 s, at most the timeouts of core/http.h).

#include <cstdint>
#include <functional>

namespace core {

// Sets the checkpoint; it returns how long it held the fetch up
// (milliseconds). An empty function removes it.
void setFetchCheckpoint(std::function<uint32_t()> checkpoint);

// Runs the checkpoint, if one is set and none is running already in this
// task (no nesting: work started by a checkpoint does not run another one).
void fetchCheckpoint();

// Milliseconds spent in checkpoints since the start, in the calling task,
// wrapping like millis():
// a duration without them is `(now - start) - (fetchHeldMs() - held_at_start)`.
uint32_t fetchHeldMs();

}  // namespace core
