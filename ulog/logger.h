// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_LOGGER_H_
#define ULOG_LOGGER_H_

#include "ulog/common.h"
#include "ulog/log_msg.h"
#include "ulog/pattern_formatter.h"
#include "ulog/sinks/sink.h"

namespace ulog {

class Logger {
 public:
  explicit Logger(const std::string& name);
  Logger(const std::string& name, SinkPtr sink);
  Logger(const std::string& name, SinksInitList sinks);

  template <typename It>
  Logger(const std::string& name, const It& begin, const It& end);

  virtual ~Logger() = default;

  Logger(const Logger&) = delete;
  Logger& operator=(const Logger&) = delete;

  const std::string& name() const;
  level_enum level() const;
  void set_level(level_enum lvl);

  template <typename... Args>
  void Trace(const char* fmt, const Args&... args);

  template <typename... Args>
  void Debug(const char* fmt, const Args&... args);

  template <typename... Args>
  void Info(const char* fmt, const Args&... args);

  template <typename... Args>
  void Warn(const char* fmt, const Args&... args);

  template <typename... Args>
  void Error(const char* fmt, const Args&... args);

  template <typename... Args>
  void Critical(const char* fmt, const Args&... args);

  void SetPattern(const std::string& pattern);
  void set_formatter(FormatterPtr formatter);
  FormatterPtr formatter() const;

  void Flush();

 protected:
  virtual void FlushInter();
  virtual void SetPatternInter(const std::string& pattern);
  virtual void SetFormatterInter(FormatterPtr formatter);
  virtual void Sink(LogMsg& msg);

  FormatterPtr formatter_ = nullptr;
  std::vector<SinkPtr> sinks_;

 private:
  bool ShouldLog(level_enum lvl) const;

  template <typename... Args>
  void Log(level_enum lvl, const char* fmt, const Args&... args);

  std::string name_;
  level_t level_;
};

template <typename It>
inline Logger::Logger(const std::string& name, const It& begin, const It& end)
    : name_(name), sinks_(begin, end) {
  formatter_ = std::make_shared<PatternFormatter>("%+");
  level_ = static_cast<int>(level_enum::info);
}

template <typename... Args>
inline void Logger::Trace(const char* fmt, const Args&... args) {
  Log(level_enum::trace, fmt, args...);
}

template <typename... Args>
inline void Logger::Debug(const char* fmt, const Args&... args) {
  Log(level_enum::debug, fmt, args...);
}

template <typename... Args>
inline void Logger::Info(const char* fmt, const Args&... args) {
  Log(level_enum::info, fmt, args...);
}

template <typename... Args>
inline void Logger::Warn(const char* fmt, const Args&... args) {
  Log(level_enum::warn, fmt, args...);
}

template <typename... Args>
inline void Logger::Error(const char* fmt, const Args&... args) {
  Log(level_enum::err, fmt, args...);
}

template <typename... Args>
inline void Logger::Critical(const char* fmt, const Args&... args) {
  Log(level_enum::critical, fmt, args...);
}

template <typename... Args>
void Logger::Log(level_enum lvl, const char* fmt, const Args&... args) {
  if (!ShouldLog(lvl)) {
    return;
  }

  LogMsg log_msg(&name(), lvl);
  fmt::format_to(std::back_inserter(log_msg.raw), fmt, args...);

  Sink(log_msg);
}

}  // namespace ulog

#endif  // ULOG_LOGGER_H_