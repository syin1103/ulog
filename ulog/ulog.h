// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_H_
#define ULOG_H_

#include <memory>
#include <string>

#include "ulog/logger.h"
#include "ulog/registry.h"
#include "ulog/sinks/sink.h"

namespace ulog {

std::shared_ptr<Logger> GetLogger(const std::string& name);

void SetPattern(const std::string& pattern);
void SetFormatter(FormatterPtr formatter);
void SetLevel(level_enum level);

void SetAsyncMode(
    std::size_t queue_size,
    const AsyncOverflowPolicy& policy = AsyncOverflowPolicy::BlockRetry,
    const std::function<void()>& worker_warmup_cb = nullptr,
    std::chrono::milliseconds flush_intervals_ms =
        std::chrono::milliseconds::zero(),
    const std::function<void()>& worker_teardown_cb = nullptr);
void SetSyncMode();

std::shared_ptr<Logger> Create(const std::string& name, SinkPtr sink);
std::shared_ptr<Logger> Create(const std::string& name, SinksInitList sinks);

template <typename It>
std::shared_ptr<Logger> Create(const std::string& name, const It& begin,
                               const It& end);

template <typename Sink, typename... Args>
std::shared_ptr<Logger> Create(const std::string& name, Args&&... args);

std::shared_ptr<Logger> BasicLoggerMt(const std::string& logger_name,
                                      const std::string& filename);
std::shared_ptr<Logger> BasicLoggerSt(const std::string& logger_name,
                                      const std::string& filename);

std::shared_ptr<Logger> StdoutLoggerMt(const std::string& logger_name);
std::shared_ptr<Logger> StdoutLoggerSt(const std::string& logger_name);

std::shared_ptr<Logger> StderrLoggerMt(const std::string& logger_name);
std::shared_ptr<Logger> StderrLoggerSt(const std::string& logger_name);

void RegisterLogger(std::shared_ptr<Logger> logger);
void Drop(const std::string& name);
void DropAll();

}  // namespace ulog

#endif  // ULOG_H_