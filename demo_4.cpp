#include "args.h"
#include "cache.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstring>
#include <format>
#include <iostream>
#include <latch>
#include <limits>
#include <numeric>
#include <optional>
#include <random>
#include <span>
#include <thread>
#include <vector>

struct counter_t {
  std::atomic<int64_t> count = 0;
};

using seconds_fp = std::chrono::duration<double, std::chrono::seconds::period>;

static std::optional<double> run(
  size_t thread_count, size_t spacing, size_t increments) {
  std::latch latches(thread_count + 1);
  std::vector<std::jthread> threads;

  auto buffer = create_buffer(
    buffer_params_t{.node_count = thread_count, .node_spacing_bytes = spacing});

  if (!buffer) {
    return std::nullopt;
  }

  construct_all<counter_t>(*buffer);

  std::vector<counter_t*> counters;
  for (size_t index = 0; index < thread_count; index++) {
    counters.push_back(type_at<counter_t>(*buffer, index));
  }

  for (auto& counter : counters) {
    threads.emplace_back(
      [&latches, counter, thread_increments = increments / thread_count] {
        latches.arrive_and_wait();
        for (size_t i = 0; i < thread_increments; i++) {
          counter->count.fetch_add(1, std::memory_order_relaxed);
        }
      });
  }

  auto before = std::chrono::steady_clock::now();
  latches.arrive_and_wait();
  threads.clear();
  auto after = std::chrono::steady_clock::now();

  destruct_all<counter_t>(*buffer);
  destroy_buffer(*buffer);

  return seconds_fp(after - before).count();
}

int main(int argc, char** argv) {
  if (
    const auto help = std::find_if(
      argv, argv + argc,
      [](const char* arg) { return strcmp(arg, "-h") == 0; });
    help != argv + argc) {
    std::cout << std::format(
      "ARGS:\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n",
      "", "--threads", "The number of threads to spawn", "", "--spacing",
      "Spacing between elements", "", "--increments",
      "Number of times to increment counter", "", "--repeats",
      "Number of times to run each test (best/minimum is returned)", "");
    return 0;
  }

  const auto threads =
    parse_numeric_argument(argc, argv, "--threads").value_or(1);
  const auto spacing =
    parse_numeric_argument(argc, argv, "--spacing").value_or(8);
  const auto increments =
    parse_numeric_argument(argc, argv, "--increments").value_or(200'000'000);
  const auto repeats =
    parse_numeric_argument(argc, argv, "--repeats").value_or(3);

  if (spacing % alignof(counter_t) != 0) {
    std::cout << std::format(
      "--spacing must be a multiple of {} bytes\n", alignof(counter_t));
    return 1;
  }

  if (threads == 0) {
    std::cout << "--threads must be at least 1\n";
    return 1;
  }

  double shortest_duration_seconds = (std::numeric_limits<double>::max)();
  for (size_t repeat = 0; repeat < repeats; ++repeat) {
    const auto duration = run(threads, spacing, increments);
    if (!duration) {
      return 1;
    }
    shortest_duration_seconds =
      (std::min)(shortest_duration_seconds, *duration);
  }
  std::cout << std::format(
    "duration: {:.4f}, threads: {}, spacing: {}\n", shortest_duration_seconds,
    threads, spacing);
  return 0;
}
