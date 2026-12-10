// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_ASYNC_LOGGER_H_
#define ULOG_ASYNC_LOGGER_H_

#include <chrono>
#include <functional>

#include "ulog/async_logger_helper.h"
#include "ulog/logger.h"

namespace ulog {

class AsyncLogger : public Logger {
 public:
  AsyncLogger(
      const std::string& name, SinkPtr sink, std::size_t queue_size,
      const AsyncOverflowPolicy& policy = AsyncOverflowPolicy::BlockRetry,
      const std::function<void()>& worker_warmup_cb = nullptr,
      const std::chrono::milliseconds& flush_interval_ms = details::zero_ms,
      const std::function<void()>& worker_teardown_cb = nullptr);

  AsyncLogger(
      const std::string& name, SinksInitList sinks, std::size_t queue_size,
      const AsyncOverflowPolicy& policy = AsyncOverflowPolicy::BlockRetry,
      const std::function<void()>& worker_warmup_cb = nullptr,
      const std::chrono::milliseconds& flush_interval_ms = details::zero_ms,
      const std::function<void()>& worker_teardown_cb = nullptr);

  template <typename It>
  AsyncLogger(
      const std::string& name, const It& begin, const It& end,
      std::size_t queue_size,
      const AsyncOverflowPolicy& policy = AsyncOverflowPolicy::BlockRetry,
      const std::function<void()>& worker_warmup_cb = nullptr,
      const std::chrono::milliseconds& flush_interval_ms = details::zero_ms,
      const std::function<void()>& worker_teardown_cb = nullptr);

  virtual ~AsyncLogger();

 protected:
  void FlushInter() override;
  void SetPatternInter(const std::string& pattern) override;
  void SetFormatterInter(FormatterPtr formatter) override;
  void Sink(LogMsg& msg) override;

 private:
  std::unique_ptr<AsyncLoggerHelper> async_logger_helper_;
};

template <typename It>
inline AsyncLogger::AsyncLogger(
    const std::string& name, const It& begin, const It& end,
    std::size_t queue_size, const AsyncOverflowPolicy& policy,
    const std::function<void()>& worker_warmup_cb,
    const std::chrono::milliseconds& flush_interval_ms,
    const std::function<void()>& worker_teardown_cb)
    : Logger(name, begin, end),
      async_logger_helper_(std::make_unique<AsyncLoggerHelper>(
          formatter_, sinks_, queue_size, policy, worker_warmup_cb,
          flush_interval_ms, worker_teardown_cb)) {}

}  // namespace ulog

#endif  // ULOG_ASYNC_LOGGER_H_