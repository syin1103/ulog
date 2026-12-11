// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#include "ulog/ulog.h"

#include "ulog/common.h"
#include "ulog/sinks/file_sink.h"
#include "ulog/sinks/stdout_sink.h"

namespace ulog {

std::shared_ptr<Logger> GetLogger(const std::string& name) {
  return Registry::Instance().Get(name);
}

void SetPattern(const std::string& pattern) {
  Registry::Instance().set_pattern(pattern);
}

void SetFormatter(FormatterPtr formatter) {
  Registry::Instance().set_formatter(formatter);
}

void SetLevel(level_enum level) { Registry::Instance().set_level(level); }

void SetAsyncMode(std::size_t queue_size, const AsyncOverflowPolicy& policy,
                  const std::function<void()>& worker_warmup_cb,
                  std::chrono::milliseconds flush_intervals_ms,
                  const std::function<void()>& worker_teardown_cb) {
  Registry::Instance().SetAsyncMode(queue_size, policy, worker_warmup_cb,
                                    flush_intervals_ms, worker_teardown_cb);
}

void SetSyncMode() { Registry::Instance().SetSyncMode(); }

void RegisterLogger(std::shared_ptr<Logger> logger) {
  Registry::Instance().Register(logger);
}

std::shared_ptr<Logger> Create(const std::string& name, SinkPtr sink) {
  return Registry::Instance().Create(name, {sink});
}

std::shared_ptr<Logger> Create(const std::string& name, SinksInitList sinks) {
  return Registry::Instance().Create(name, sinks.begin(), sinks.end());
}

template <typename It>
std::shared_ptr<Logger> Create(const std::string& name, const It& begin,
                               const It& end) {
  return Registry::Instance().Create(name, begin, end);
}

template <typename Sink, typename... Args>
std::shared_ptr<Logger> Create(const std::string& name, Args&&... args) {
  SinkPtr sink = std::make_shared<Sink>(args...);
  return Registry::Instance().Create(name, sink);
}

std::shared_ptr<Logger> BasicLoggerMt(const std::string& logger_name,
                                      const std::string& filename) {
  return Create<sinks::FileSinkMt>(logger_name, filename);
}

std::shared_ptr<Logger> BasicLoggerSt(const std::string& logger_name,
                                      const std::string& filename) {
  return Create<sinks::FileSinkSt>(logger_name, filename);
}

std::shared_ptr<Logger> StdoutLoggerMt(const std::string& logger_name) {
  return Create<sinks::StdoutSinkMt>(logger_name);
}

std::shared_ptr<Logger> StdoutLoggerSt(const std::string& logger_name) {
  return Create<sinks::StdoutSinkSt>(logger_name);
}

std::shared_ptr<Logger> StderrLoggerMt(const std::string& logger_name) {
  return Create<sinks::StderrSinkMt>(logger_name);
}
std::shared_ptr<Logger> StderrLoggerSt(const std::string& logger_name) {
  return Create<sinks::StderrSinkSt>(logger_name);
}

void Drop(const std::string& name) { Registry::Instance().Drop(name); }

void DropAll() { Registry::Instance().DropAll(); }

}  // namespace ulog