// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_COMMON_H_
#define ULOG_COMMON_H_

#include <atomic>
#include <chrono>
#include <initializer_list>
#include <memory>
#include <string>

namespace ulog {

class Formatter;

namespace sinks {
class Sink;
}

using FormatterPtr = std::shared_ptr<Formatter>;
using SinkPtr = std::shared_ptr<sinks::Sink>;
using SinksInitList = std::initializer_list<SinkPtr>;

using level_t = std::atomic_int;

enum class level_enum {
  trace = 0,
  debug = 1,
  info = 2,
  warn = 3,
  err = 4,
  critical = 5,
  off = 6
};

static const char* level_list[]{"trace", "debug",    "info", "warn",
                                "error", "critical", "off"};

inline const char* ToLevelString(level_enum lvl) {
  return level_list[static_cast<int>(lvl)];
}

namespace details {

struct null_mutex {
  void lock() {}
  void unlock() {}
  bool try_lock() { return true; }
};

// chrono constant
constexpr auto zero_ms = std::chrono::milliseconds::zero();

}  // namespace details

enum class AsyncOverflowPolicy {
  BlockRetry,  // Default, block/yield/sleep until message can be enqueued
  Discard      // Discard the message it enqueue fails
};

}  // namespace ulog

#endif  // ULOG_COMMON_H_