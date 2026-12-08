// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

#include <gtest/gtest.h>
#include <ulog/async_logger.h>
#include <ulog/sinks/file_sink.h>
#include <ulog/sinks/stdout_sink.h>

using ulog::AsyncLogger;
using ulog::SinkPtr;
using ulog::sinks::FileSinkMt;
using ulog::sinks::StderrSinkMt;
using ulog::sinks::StdoutSinkMt;

constexpr int QUEUE_SIZE = 1048576;

TEST(AsyncLoggerTest, basic) {
  SinkPtr file_sink = std::make_shared<FileSinkMt>("async_logger_test.log");
  SinkPtr out_sink = StdoutSinkMt::Instance();
  SinkPtr err_sink = StderrSinkMt::Instance();
  AsyncLogger logger("TestLogger", {out_sink, err_sink, file_sink}, QUEUE_SIZE);

  logger.Trace("This is a trace mesasge.");  // not displayed
  logger.Debug("This is a debug mesasge.");  // not displayed
  logger.Info("This is an info mesasge.");
  logger.Warn("This is a warning mesasge.");
  logger.Error("This is an error mesasge.");

  logger.Flush();
}