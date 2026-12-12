#include "core/body_reader.h"

#include <algorithm>

#include "core/fetch_checkpoint.h"

namespace core {

BodyReader::BodyReader(ByteSource& source, const BodyLimits& limits)
    : source_(source), limits_(limits), held_start_ms_(fetchHeldMs()) {
  if (limits_.chunked) limits_.length = -1;
}

int BodyReader::next() {
  while (!finished_) {
    if (limits_.length >= 0 && raw_bytes_ >= limits_.length) break;
    if (limits_.max_bytes > 0 && raw_bytes_ >= static_cast<int64_t>(limits_.max_bytes)) {
      too_large_ = true;
      break;
    }
    const int c = rawByte();
    if (c < 0) break;
    raw_bytes_++;
    if (!limits_.chunked) {
      bytes_++;
      return c;
    }
    const int body = decoder_.feed(static_cast<uint8_t>(c));
    if (decoder_.failed()) {
      incomplete_ = true;
      break;
    }
    if (decoder_.finished()) break;
    if (body != ChunkedDecoder::kNoByte) {
      bytes_++;
      return body;
    }
  }
  finished_ = true;
  return -1;
}

// Next byte from the network, -1 at the end, after idle_ms without data or
// after limit_ms. Runs the checkpoint (core/fetch_checkpoint.h) once per
// block and every kPausesPerCheck pauses while waiting; its time counts for
// neither limit.
int BodyReader::rawByte() {
  if (block_pos_ < block_size_) return block_[block_pos_++];
  fetchCheckpoint();
  if (overTime()) return -1;
  size_t want = kBlock;
  if (limits_.length >= 0) {
    want = static_cast<size_t>(std::min<int64_t>(want, limits_.length - raw_bytes_));
  }
  const uint32_t idle_start = source_.nowMs();
  const uint32_t idle_held = fetchHeldMs();
  uint32_t pauses = 0;
  while (true) {
    const int n = source_.read(block_, want);
    if (n > 0) {
      block_size_ = static_cast<size_t>(n);
      block_pos_ = 0;
      return block_[block_pos_++];
    }
    if (n < 0) {
      // Closed: complete only if no length was promised (HTTP/1.0 without
      // length ends with the connection).
      if (limits_.length >= 0 || (limits_.chunked && !decoder_.finished())) incomplete_ = true;
      return -1;
    }
    if (source_.nowMs() - idle_start - (fetchHeldMs() - idle_held) >= limits_.idle_ms) {
      timed_out_ = true;
      return -1;
    }
    source_.pause();
    if (++pauses % kPausesPerCheck == 0) {
      fetchCheckpoint();
      if (overTime()) return -1;
    }
  }
}

bool BodyReader::overTime() {
  const uint32_t held = fetchHeldMs() - held_start_ms_;
  if (limits_.limit_ms > 0 && source_.nowMs() - limits_.start_ms - held >= limits_.limit_ms) {
    too_long_ = true;
  }
  return too_long_;
}

}  // namespace core
