// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_ASYNC_LOGGER_HELPER_
#define ULOG_ASYNC_LOGGER_HELPER_

#include <functional>
#include <thread>
#include <vector>

#include "ulog/async_msg.h"
#include "ulog/mpmc_bounded_q.h"

namespace ulog {

class AsyncLoggerHelper {
 public:
  AsyncLoggerHelper(FormatterPtr formatter, std::vector<SinkPtr> sinks,
                    std::size_t queue_size, const AsyncOverflowPolicy& policy,
                    const std::function<void()>& worker_warmup_cb,
                    const std::chrono::milliseconds& flush_interval_ms,
                    const std::function<void()>& worker_teardown_cb);
  ~AsyncLoggerHelper();

  void Flush();
  void set_formatter(FormatterPtr formatter);
  void Sink(LogMsg& msg);

 private:
  void WorkLoop();
  void PushMsg(AsyncMsg&& msg);

  FormatterPtr formatter_;
  std::vector<SinkPtr> sinks_;
  const std::function<void()> worker_warmup_cb_;
  const std::function<void()> worker_teardown_cb_;
  const AsyncOverflowPolicy policy_;
  const std::chrono::milliseconds flush_interval_ms_;

  details::mpmc_bounded_queue<AsyncMsg> queue_;
  std::thread worker_;
};

inline AsyncLoggerHelper::AsyncLoggerHelper(
    FormatterPtr formatter, std::vector<SinkPtr> sinks, std::size_t queue_size,
    const AsyncOverflowPolicy& policy,
    const std::function<void()>& worker_warmup_cb,
    const std::chrono::milliseconds& flush_interval_ms,
    const std::function<void()>& worker_teardown_cb)
    : formatter_(formatter),
      sinks_(sinks),
      queue_(queue_size),
      policy_(policy),
      worker_warmup_cb_(worker_warmup_cb),
      flush_interval_ms_(flush_interval_ms),
      worker_teardown_cb_(worker_teardown_cb),
      worker_(&AsyncLoggerHelper::WorkLoop, this) {}

inline AsyncLoggerHelper::~AsyncLoggerHelper() { worker_.join(); }

inline void AsyncLoggerHelper::set_formatter(FormatterPtr formatter) {
  formatter_ = formatter;
}

inline void AsyncLoggerHelper::Flush() {}
inline void AsyncLoggerHelper::Sink(LogMsg& msg) {}

inline void AsyncLoggerHelper::WorkLoop() {}
inline void AsyncLoggerHelper::PushMsg(AsyncMsg&& msg) {}

}  // namespace ulog

#endif  // ULOG_ASYNC_LOGGER_HELPER_