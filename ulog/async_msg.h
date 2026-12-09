// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#ifndef ULOG_ASYNC_MSG_H_
#define ULOG_ASYNC_MSG_H_

#include <fmt/format.h>

#include <string>

#include "ulog/common.h"
#include "ulog/log_msg.h"

namespace ulog {

enum class AsyncMsgType { Log = 0, Flush, Terminate };

struct AsyncMsg {
  AsyncMsg(AsyncMsgType msg_type) : type(msg_type) {}
  AsyncMsg(const LogMsg& msg)
      : level(msg.level),
        thread_id(msg.thread_id),
        time(msg.time),
        type(AsyncMsgType::Log),
        txt(msg.raw.data(), msg.raw.size()) {
    logger_name = *msg.logger_name;
  }

  AsyncMsg() = default;
  ~AsyncMsg() = default;
  AsyncMsg(const AsyncMsg&) = delete;
  AsyncMsg& operator=(const AsyncMsg&) = delete;

  AsyncMsg(AsyncMsg&& other) noexcept
      : logger_name(std::move(other.logger_name)),
        level(std::move(other.level)),
        thread_id(std::move(other.thread_id)),
        time(std::move(other.time)),
        txt(std::move(other.txt)),
        type(std::move(other.type)) {}

  AsyncMsg& operator=(AsyncMsg&& other) noexcept {
    logger_name = std::move(other.logger_name);
    level = std::move(other.level);
    thread_id = std::move(other.thread_id);
    time = std::move(other.time);
    txt = std::move(other.txt);
    type = std::move(other.type);
    return *this;
  }

  void FillLogMsg(LogMsg& msg) {
    msg.logger_name = &logger_name;
    msg.level = level;
    msg.thread_id = thread_id;
    msg.time = time;
    fmt::format_to(std::back_inserter(msg.raw), "{}", txt.c_str());
  }

  std::string logger_name;
  level_enum level;
  uint64_t thread_id;
  std::chrono::system_clock::time_point time;
  std::string txt;
  AsyncMsgType type;
};

}  // namespace ulog

#endif  // ULOG_ASYNC_MSG_H_