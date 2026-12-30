// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

/*
 * ulog benchmarks
 */

#include <chrono>
#include <iostream>
#include <memory>

#include "ulog/logger.h"
#include "ulog/sinks/file_sink.h"
#include "ulog/ulog.h"

using LoggerPtr = std::shared_ptr<ulog::Logger>;
using std::chrono::duration;
using std::chrono::duration_cast;

void BenchSt(int count, LoggerPtr logger) {
  std::string name = logger->name();
  std::cout << "Single Thread Test, logger: " << name << std::endl;

  auto start = std::chrono::system_clock::now();
  for (int i = 0; i < count; i++) {
    logger->Info("logger name: {}, message number: {}", name, i);
  }
  auto finish = std::chrono::system_clock::now();
  auto cost = duration_cast<duration<double>>(finish - start).count();
  int perf = int(count / cost);
  std::cout << "logger: " << name << ", count: " << count << ", " << perf
            << "/sec" << std::endl;
}

void BenchMt(int count, LoggerPtr logger, int thread_count) {}

int main() {
  constexpr int COUNT = 1000000;

  auto basic_logger_st = ulog::BasicLoggerSt("BasicLoggerSt", "bench.log");
  BenchSt(COUNT, basic_logger_st);

  return 0;
}