// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#include <iostream>

#include "ulog/sinks/stdout_sink.h"
#include "ulog/ulog.h"

using namespace ulog;

void BasicLoggerFileExample() {
  SetLevel(level_enum::trace);

  auto file_logger = BasicLoggerMt("file_logger", "example.log");
  file_logger->Trace("This is a trace mesasge.");
  file_logger->Debug("This is a debug mesasge.");
  file_logger->Info("This is an info mesasge.");
  file_logger->Warn("This is a warning mesasge.");
  file_logger->Error("This is an error mesasge.");

  file_logger->Flush();
}

void AsyncLoggerFileExample() {
  constexpr std::size_t queue_size = 4096;
  ulog::SetAsyncMode(queue_size);
  auto file_logger = BasicLoggerMt("async_file_logger", "example.log");
  file_logger->Trace("This is a trace mesasge.");
  file_logger->Debug("This is a debug mesasge.");
  file_logger->Info("This is an info mesasge.");
  file_logger->Warn("This is a warning mesasge.");
  file_logger->Error("This is an error mesasge.");

  SetSyncMode();
}

int main() {
  SetPattern("[%n][%l][%t][%Y-%m-%d] %v");
  SetLevel(level_enum::debug);

  auto stdout_logger = StdoutLoggerSt("stdout");
  stdout_logger->Debug("This is a debug message.");
  stdout_logger->Info("This is an info message.");
  stdout_logger->Warn("This is a warning message.");

  auto stderr_logger =
      std::make_shared<Logger>("stderr", sinks::StderrSinkMt::Instance());
  RegisterLogger(stderr_logger);

  // change pattern
  Registry::Instance().set_pattern("[%n][%l][%Y-%m-%d] %v");
  auto tmp = GetLogger("stderr");
  if (tmp != nullptr) {
    tmp->Error("This is an error message.");
  }

  BasicLoggerFileExample();
  AsyncLoggerFileExample();

  Drop("stdout");
  if (GetLogger("stdout") == nullptr) {
    std::cout << "stdout logger dropped successfully." << std::endl;
  }

  DropAll();

  return 0;
}