// Copyright(c) 2026 syin1103.
// Distributed under the MIT License (http://opensource.org/licenses/MIT)

/*
 * ulog benchmarks
 */

#include <atomic>
#include <chrono>
#include <exception>
#include <iostream>
#include <memory>
#include <thread>
#include <vector>

#include "ulog/logger.h"
#include "ulog/ulog.h"

using LoggerPtr = std::shared_ptr<ulog::Logger>;
using std::chrono::duration;
using std::chrono::duration_cast;

void BenchSt(int count, LoggerPtr logger) {
  std::string name = logger->name();
  std::cout << "Single-Thread Test, logger: " << name << std::endl;

  auto start = std::chrono::system_clock::now();
  for (int i = 0; i < count; i++) {
    logger->Info("logger name: {}, message number: {}", name, i);
  }
  auto finish = std::chrono::system_clock::now();
  auto cost = duration_cast<duration<double>>(finish - start).count();
  int perf = int(count / cost);
  std::cout << "logger: " << name << ", count: " << count << ", cost: " << cost
            << "s, " << perf << "/sec" << std::endl;
}

void BenchMt(int count, LoggerPtr logger, int thread_count) {
  std::string name = logger->name();
  std::cout << "Muti-Thread Test, logger: " << name << std::endl;

  std::vector<std::thread> threads;
  std::atomic<int> msg_count{0};

  auto start = std::chrono::system_clock::now();
  for (int i = 0; i < thread_count; i++) {
    threads.push_back(std::thread([&] {
      for (;;) {
        int current_count = msg_count++;
        if (current_count >= count) {
          break;
        }
        logger->Info("logger name: {}, message number: {}", name, i);
      }
    }));
  }

  for (auto& t : threads) {
    t.join();
  }
  auto finish = std::chrono::system_clock::now();

  auto cost = duration_cast<duration<double>>(finish - start).count();
  int perf = int(count / cost);
  std::cout << "logger: " << name << ", count: " << count << ", cost: " << cost
            << "s, " << perf << "/sec" << std::endl;
}

int main() {
  constexpr int COUNT = 1000000;
  constexpr int THREADS = 5;
  constexpr int QUEUE_SIZE = 1048576;
  constexpr int TRIES = 3;

  try {
    auto basic_logger_st = ulog::BasicLoggerSt("BasicLoggerSt", "bench.log");
    BenchSt(COUNT, basic_logger_st);

    auto basic_logger_mt = ulog::BasicLoggerMt("BasicLoggerMt", "bench.log");
    BenchMt(COUNT, basic_logger_mt, THREADS);

    ulog::SetAsyncMode(QUEUE_SIZE);
    for (int i = 0; i < TRIES; i++) {
      auto logger = ulog::BasicLoggerMt("AsyncBasicLoggerMt", "bench.log");
      BenchMt(COUNT, logger, THREADS);
      ulog::Drop(logger->name());
    }
  } catch (std::exception& ex) {
    std::cerr << "Error: " << ex.what() << std::endl;
    return -1;
  }

  return 0;
}