#pragma once

// Body of an HTTP answer as a sequence of bytes (core/http.cpp): reads the
// network in blocks, waits for data up to a time without data, ends after
// Content-Length bytes or with the connection, removes chunk lengths if
// needed and stops at a time limit or a size limit. While it reads and
// waits it runs the checkpoint of core/fetch_checkpoint.h; the time spent
// there counts for neither time limit. Stopping at the length means the closed connection
// is never read (some servers, e.g. Google Calendar, close it without a TLS
// close notification: "ssl_client ... (-76)" in the log).
//
// Separate from the network library, so the tests run it on the PC with a
// made-up connection.

#include <cstddef>
#include <cstdint>

#include "core/chunked.h"

namespace core {

// What the body reader reads from: the connection on the device, a fake in
// the tests.
class ByteSource {
 public:
  virtual ~ByteSource() = default;
  // Up to size bytes into data: how many were read, 0 if nothing has
  // arrived yet, -1 if the connection is closed and nothing is left.
  virtual int read(uint8_t* data, size_t size) = 0;
  // Monotonic milliseconds, and a short pause while nothing arrives.
  virtual uint32_t nowMs() = 0;
  virtual void pause() = 0;
};

struct BodyLimits {
  int64_t length = -1;       // Content-Length, negative if unknown
  bool chunked = false;      // "Transfer-Encoding: chunked"
  uint32_t idle_ms = 10000;  // longest time without data
  uint32_t limit_ms = 0;     // longest time since start_ms (0: none), without checkpoints
  uint32_t start_ms = 0;     // start of the request (nowMs())
  size_t max_bytes = 0;      // most bytes from the network (0: none)
};

class BodyReader {
 public:
  BodyReader(ByteSource& source, const BodyLimits& limits);

  // The next byte of the body, -1 at its end or when reading stopped.
  int next();

  size_t bytes() const { return bytes_; }            // body bytes handed out
  int64_t length() const { return limits_.length; }  // Content-Length, -1 if unknown
  bool timedOut() const { return timed_out_; }       // idle_ms without data
  bool tooLong() const { return too_long_; }         // limit_ms reached
  bool tooLarge() const { return too_large_; }       // max_bytes reached
  // The connection ended before Content-Length or before the last chunk,
  // or a chunk length was malformed: the body is cut off.
  bool incomplete() const { return incomplete_; }
  bool finished() const { return finished_; }

 private:
  int rawByte();
  bool overTime();

  static constexpr size_t kBlock = 512;  // also how often the checkpoint runs
  static constexpr uint32_t kPausesPerCheck = 50;

  ByteSource& source_;
  BodyLimits limits_;
  uint32_t held_start_ms_;  // fetchHeldMs() at the start
  ChunkedDecoder decoder_;
  uint8_t block_[kBlock];
  size_t block_size_ = 0;
  size_t block_pos_ = 0;
  int64_t raw_bytes_ = 0;
  size_t bytes_ = 0;
  bool finished_ = false;
  bool timed_out_ = false;
  bool too_long_ = false;
  bool too_large_ = false;
  bool incomplete_ = false;
};

}  // namespace core
