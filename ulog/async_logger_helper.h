// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_ASYNC_LOGGER_HELPER_
#define ULOG_ASYNC_LOGGER_HELPER_

#include <exception>
#include <functional>
#include <stdexcept>
#include <thread>
#include <vector>

#include "ulog/async_msg.h"
#include "ulog/formatter.h"
#include "ulog/mpmc_bounded_q.h"
#include "ulog/sinks/sink.h"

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
  bool ProcessNextMsg();
  void ThrowIfBadWorker();

  using time_point = std::chrono::system_clock::time_point;
  void SleepOrYield(time_point now, time_point last);
  void HandleFlush(time_point& now, time_point& last);

  FormatterPtr formatter_;
  std::vector<SinkPtr> sinks_;
  const std::function<void()> worker_warmup_cb_;
  const std::function<void()> worker_teardown_cb_;
  const AsyncOverflowPolicy policy_;
  const std::chrono::milliseconds flush_interval_ms_;

  details::mpmc_bounded_queue<AsyncMsg> queue_;
  std::thread worker_;
  bool flush_flag_ = false;
  bool terminate_flag_ = false;

  time_point last_flush_time_;
  time_point last_pop_time_;
  std::shared_ptr<std::exception> last_worker_ex_;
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

inline AsyncLoggerHelper::~AsyncLoggerHelper() {
  try {
    PushMsg(AsyncMsgType::Terminate);
    worker_.join();
  } catch (...) {
    // don't crash
  }
}

inline void AsyncLoggerHelper::set_formatter(FormatterPtr formatter) {
  formatter_ = formatter;
}

inline void AsyncLoggerHelper::Flush() {
  PushMsg(AsyncMsg(AsyncMsgType::Flush));
}

inline void AsyncLoggerHelper::Sink(LogMsg& msg) { PushMsg(AsyncMsg(msg)); }

inline void AsyncLoggerHelper::WorkLoop() {
  try {
    if (worker_warmup_cb_) {
      worker_warmup_cb_();
    }

    last_flush_time_ = std::chrono::system_clock::now();
    last_pop_time_ = std::chrono::system_clock::now();
    while (ProcessNextMsg());

    if (worker_teardown_cb_) {
      worker_teardown_cb_();
    }
  } catch (const std::exception& ex) {
    auto ex_str = std::string("async worker exception: ") + ex.what();
    last_worker_ex_ = std::make_shared<std::runtime_error>(ex_str);
  } catch (...) {
    auto ex_str = std::string("async worker exception: ");
    last_worker_ex_ = std::make_shared<std::runtime_error>(ex_str);
  }
}

inline bool AsyncLoggerHelper::ProcessNextMsg() {
  AsyncMsg async_msg;
  if (queue_.dequeue(async_msg)) {
    last_pop_time_ = std::chrono::system_clock::now();
    switch (async_msg.type) {
      case AsyncMsgType::Flush:
        flush_flag_ = true;
        break;
      case AsyncMsgType::Terminate:
        flush_flag_ = true;
        terminate_flag_ = true;
        break;
      default:
        LogMsg log_msg;
        async_msg.FillLogMsg(log_msg);
        formatter_->Format(log_msg);
        for (auto& sink : sinks_) {
          sink->Log(log_msg);
        }
    }
    return true;
  } else {
    auto now = std::chrono::system_clock::now();
    HandleFlush(now, last_flush_time_);
    SleepOrYield(now, last_pop_time_);
    return !terminate_flag_;
  }
}

inline void AsyncLoggerHelper::PushMsg(AsyncMsg&& msg) {
  ThrowIfBadWorker();
  auto last = std::chrono::system_clock::now();
  while (!queue_.enqueue(std::move(msg)) &&
         policy_ != AsyncOverflowPolicy::Discard) {
    auto now = std::chrono::system_clock::now();
    SleepOrYield(now, last);
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

inline void AsyncLoggerHelper::SleepOrYield(time_point now, time_point last) {
  auto duration = now - last;
  if (duration < std::chrono::microseconds(50)) {
    return;
  }

  if (duration < std::chrono::microseconds(100)) {
    return std::this_thread::yield();
  }

  if (duration <= std::chrono::milliseconds(200)) {
    return std::this_thread::sleep_for(std::chrono::milliseconds(20));
  }

  return std::this_thread::sleep_for(std::chrono::milliseconds(200));
}

inline void AsyncLoggerHelper::HandleFlush(time_point& now, time_point& last) {
  auto duration = now - last;
  bool should_flush = (flush_flag_ || duration >= flush_interval_ms_);
  if (should_flush) {
    for (auto& sink : sinks_) {
      sink->Flush();
    }
    now = last = std::chrono::system_clock::now();
    flush_flag_ = false;
  }
}

inline void AsyncLoggerHelper::ThrowIfBadWorker() {
  if (last_worker_ex_ != nullptr) {
    auto ex = std::move(last_worker_ex_);
    throw *ex;
  }
}

}  // namespace ulog

#endif  // ULOG_ASYNC_LOGGER_HELPER_