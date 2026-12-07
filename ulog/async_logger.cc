// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#include "ulog/async_logger.h"

#include "ulog/async_logger_helper.h"

namespace ulog {

AsyncLogger::AsyncLogger(const std::string& name, SinkPtr sink,
                         std::size_t queue_size,
                         const AsyncOverflowPolicy& policy,
                         const std::function<void()>& worker_warmup_cb,
                         const std::chrono::milliseconds& flush_interval_ms,
                         const std::function<void()>& worker_teardown_cb)
    : AsyncLogger(name, {sink}, queue_size, policy, worker_warmup_cb,
                  flush_interval_ms, worker_teardown_cb) {}

AsyncLogger::AsyncLogger(const std::string& name, SinksInitList sinks,
                         std::size_t queue_size,
                         const AsyncOverflowPolicy& policy,
                         const std::function<void()>& worker_warmup_cb,
                         const std::chrono::milliseconds& flush_interval_ms,
                         const std::function<void()>& worker_teardown_cb)
    : AsyncLogger(name, sinks.begin(), sinks.end(), queue_size, policy,
                  worker_warmup_cb, flush_interval_ms, worker_teardown_cb) {}

AsyncLogger::~AsyncLogger() {}

void AsyncLogger::FlushInter() { async_logger_helper_->Flush(); }

void AsyncLogger::SetPatternInter(const std::string& pattern) {
  formatter_ = std::make_shared<PatternFormatter>(pattern);
  async_logger_helper_->set_formatter(formatter_);
}

void AsyncLogger::SetFormatterInter(FormatterPtr formatter) {
  formatter_ = formatter;
  async_logger_helper_->set_formatter(formatter_);
}

void AsyncLogger::Sink(LogMsg& msg) { async_logger_helper_->Sink(msg); }

}  // namespace ulog
