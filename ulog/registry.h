// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_REGISTRY_H_
#define ULOG_REGISTRY_H_

#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

#include "ulog/async_logger.h"
#include "ulog/common.h"
#include "ulog/logger.h"

namespace ulog {

template <typename Mutex>
class RegistryT {
 public:
  ~RegistryT<Mutex>(){};

  static RegistryT<Mutex>& Instance() {
    static RegistryT<Mutex> instance;
    return instance;
  }

  template <typename It>
  std::shared_ptr<Logger> Create(const std::string& name, const It& begin,
                                 const It& end) {
    std::lock_guard<Mutex> lock(mutex_);
    ThrowIfExists(name);

    std::shared_ptr<Logger> logger = nullptr;
    if (async_mode_) {
      logger = std::make_shared<AsyncLogger>(
          name, begin, end, queue_size_, policy_, worker_warmup_cb_,
          flush_intervals_ms_, worker_teardown_cb_);
    } else {
      logger = std::make_shared<Logger>(name, begin, end);
    }

    if (formatter_) {
      logger->set_formatter(formatter_);
    }
    logger->set_level(level_);
    loggers_[name] = logger;
    return logger;
  }

  std::shared_ptr<Logger> Create(const std::string& name, SinksInitList sinks) {
    return Create(name, sinks.begin(), sinks.end());
  }

  std::shared_ptr<Logger> Create(const std::string& name, SinkPtr sink) {
    return Create(name, {sink});
  }

  void Register(std::shared_ptr<Logger> logger) {
    std::lock_guard<Mutex> lock_(mutex_);
    ThrowIfExists(logger->name());
    loggers_[logger->name()] = logger;
  }

  std::shared_ptr<Logger> Get(const std::string& name) {
    std::lock_guard<Mutex> lock_(mutex_);
    auto it = loggers_.find(name);
    return it != loggers_.end() ? it->second : nullptr;
  }

  void Drop(const std::string& name) {
    std::lock_guard<Mutex> lock_(mutex_);
    loggers_.erase(name);
  }
  void DropAll() {
    std::lock_guard<Mutex> lock_(mutex_);
    loggers_.clear();
  }

  void SetAsyncMode(std::size_t queue_size, const AsyncOverflowPolicy& policy,
                    const std::function<void()>& worker_warmup_cb,
                    std::chrono::milliseconds& flush_intervals_ms,
                    const std::function<void()>& worker_teardown_cb) {
    std::lock_guard<Mutex> lock(mutex_);
    queue_size_ = queue_size;
    policy_ = policy;
    worker_warmup_cb_ = worker_warmup_cb;
    flush_intervals_ms_ = flush_intervals_ms;
    worker_teardown_cb_ = worker_teardown_cb;
  }

  void SetSyncMode() {
    std::lock_guard<Mutex> lock(mutex_);
    async_mode_ = false;
  }

  void set_formatter(FormatterPtr formatter) {
    std::lock_guard<Mutex> lock_(mutex_);
    formatter_ = formatter;
    for (auto& item : loggers_) {
      item.second->set_formatter(formatter_);
    }
  }

  void set_pattern(const std::string& pattern) {
    std::lock_guard<Mutex> lock_(mutex_);
    formatter_ = std::make_shared<PatternFormatter>(pattern);
    for (auto& item : loggers_) {
      item.second->set_formatter(formatter_);
    }
  }

  void set_level(level_enum level) {
    std::lock_guard<Mutex> lock_(mutex_);
    level_ = level;
    for (auto& item : loggers_) {
      item.second->set_level(level_);
    }
  }

 private:
  RegistryT<Mutex>() : level_(level_enum::info), async_mode_(false){};
  RegistryT<Mutex>(const RegistryT<Mutex>&) = delete;
  RegistryT<Mutex>& operator=(const RegistryT<Mutex>&) = delete;

  void ThrowIfExists(const std::string& name) {
    auto it = loggers_.find(name);
    if (it != loggers_.end()) {
      throw std::runtime_error("Logger already exists");
    }
  }

  Mutex mutex_;
  level_enum level_;
  FormatterPtr formatter_;
  std::unordered_map<std::string, std::shared_ptr<Logger>> loggers_;

  bool async_mode_;
  std::size_t queue_size_;
  AsyncOverflowPolicy policy_;
  std::function<void()> worker_warmup_cb_;
  std::function<void()> worker_teardown_cb_;
  std::chrono::milliseconds flush_intervals_ms_;
};

#ifdef ULOG_NO_REGISTRY_MUTEX
using Registry = RegistryT<details::null_mutex>;
#else
using Registry = RegistryT<std::mutex>;
#endif

}  // namespace ulog

#endif  // ULOG_REGISTRY_H_