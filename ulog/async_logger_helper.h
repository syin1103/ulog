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
  bool ProcessNextMsg();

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
  terminate_flag_ = true;
  worker_.join();
}

inline void AsyncLoggerHelper::set_formatter(FormatterPtr formatter) {
  formatter_ = formatter;
}

inline void AsyncLoggerHelper::Flush() {
  AsyncMsg msg(AsyncMsgType::Flush);
  PushMsg(std::move(msg));
}

inline void AsyncLoggerHelper::Sink(LogMsg& msg) { PushMsg(AsyncMsg(msg)); }

inline void AsyncLoggerHelper::WorkLoop() {
  if (worker_warmup_cb_) {
    worker_warmup_cb_();
  }

  while (ProcessNextMsg());

  if (worker_teardown_cb_) {
    worker_teardown_cb_();
  }
}

inline bool AsyncLoggerHelper::ProcessNextMsg() {
  AsyncMsg async_msg;
  if (queue_.dequeue(async_msg)) {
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
          // sink->Flush();
        }
    }
    return true;
  } else {
    if (flush_flag_) {
      for (auto& sink : sinks_) {
        sink->Flush();
      }
    }
    return !terminate_flag_;
  }
}

inline void AsyncLoggerHelper::PushMsg(AsyncMsg&& msg) {
  while (!queue_.enqueue(std::move(msg)) &&
         policy_ != AsyncOverflowPolicy::Discard) {
    // TODO(syin1103): implement yield or sleep policy
    std::this_thread::sleep_for(std::chrono::milliseconds(10));
  }
}

}  // namespace ulog

#endif  // ULOG_ASYNC_LOGGER_HELPER_