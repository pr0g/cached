#include "cache.h"
#include "args.h"
#include "chase.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <format>
#include <functional>
#include <iostream>
#include <limits>
#include <memory>
#include <numeric>
#include <optional>
#include <random>
#include <utility>

#if defined(_MSC_VER)
#define NOINLINE __declspec(noinline)
#elif defined(__clang__) || defined(__GNUC__)
#define NOINLINE __attribute__((noinline))
#else
#define NOINLINE
#endif

#if defined(__clang__) || defined(__GNUC__)
#define do_not_optimize(value) asm volatile("" : : "r"(value) : "memory")
#elif defined(_MSC_VER)
#include <intrin.h>
namespace detail {
  inline __declspec(noinline) void UseCharPointer(const volatile char* p) {
    (void)p;
  }
} // namespace detail
template<typename T>
__forceinline void do_not_optimize(const T& value) {
  detail::UseCharPointer(reinterpret_cast<const volatile char*>(&value));
  _ReadWriteBarrier();
}
template<typename T>
__forceinline void do_not_optimize(T& value) {
  detail::UseCharPointer(reinterpret_cast<const volatile char*>(&value));
  _ReadWriteBarrier();
}
#else
#error "Provide a compiler-specific do_not_optimize implementation"
#endif

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__) || defined(__linux__)
#include <sys/mman.h>
#else
#error "Unsupported platform"
#endif

void* allocate_virtual_memory(const size_t allocation_size_bytes) {
#if defined(_WIN32)
  return VirtualAlloc(
    nullptr, allocation_size_bytes, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
#elif defined(__APPLE__) || defined(__linux__)
  void* memory = mmap(
    nullptr, allocation_size_bytes, PROT_READ | PROT_WRITE,
    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  return memory == MAP_FAILED ? nullptr : memory;
#else
#error "Unsupported platform"
#endif
}

void deallocate_memory(void* data, const size_t allocation_bytes) {
  if (data == nullptr) {
    return;
  }
#if defined(_WIN32)
  VirtualFree(data, 0, MEM_RELEASE);
#elif defined(__APPLE__) || defined(__linux__)
  munmap(data, allocation_bytes);
#else
#error "Unsupported platform"
#endif
}

namespace {
  size_t step_offset(const buffer_t& buffer, const size_t index) {
    if (buffer.params.step_bytes == 0) {
      return 0;
    }
    const size_t steps_per_space =
      buffer.params.spacing_bytes / buffer.params.step_bytes;
    return (index % steps_per_space) * buffer.params.step_bytes;
  }
} // namespace

bool buffer_params_valid(const buffer_params_t& buffer_params) {
  const size_t allocation_bytes =
    buffer_params.count * buffer_params.spacing_bytes;
  constexpr size_t size_64_gibibytes = 68'719'476'736;
  if (allocation_bytes > size_64_gibibytes) {
    std::cerr << std::format(
      "Allocation size of {}, with count: {} and spacing: {} is not "
      "supported\n",
      allocation_bytes, buffer_params.count, buffer_params.spacing_bytes);
    return false;
  }
  if (buffer_params.step_bytes >= buffer_params.spacing_bytes) {
    std::cerr << std::format(
      "Step bytes {} must be less than spacing bytes {}\n",
      buffer_params.step_bytes, buffer_params.spacing_bytes);
    return false;
  }
  return true;
}

void* storage(buffer_t& buffer, const size_t index) {
  return buffer.memory + index * buffer.params.spacing_bytes
       + step_offset(buffer, index);
}

std::optional<traversal_e> traversal_from_arg(std::string_view traversal) {
  if (traversal == "random") {
    return traversal_e::random;
  }
  if (traversal == "sequential") {
    return traversal_e::sequential;
  }
  return std::nullopt;
}

std::optional<traversal_e> traversal_arg_helper(int argc, char** argv) {
  const auto traversal_arg =
    parse_string_argument(argc, argv, "--traversal").value_or("sequential");
  const auto traversal = traversal_from_arg(traversal_arg);
  if (!traversal.has_value()) {
    std::cerr << std::format(
      "Unrecognised --traversal argument \"{}\". Supported: "
      "\"sequential\", \"random\"\n",
      traversal_arg);
    return std::nullopt;
  }
  return traversal;
}

std::vector<size_t> build_indices(size_t count, const traversal_e traversal) {
  std::vector<size_t> indices(count);
  std::iota(indices.begin(), indices.end(), 0);
  if (traversal == traversal_e::random) {
    shuffle_indices(indices);
  }
  return indices;
}

void shuffle_indices(std::span<size_t> indices) {
  std::random_device r;
  std::mt19937 e(r());
  std::shuffle(indices.begin(), indices.end(), e);
}

std::optional<buffer_t> create_buffer(buffer_params_t buffer_params) {
  if (!buffer_params_valid(buffer_params)) {
    return std::nullopt;
  }

  const auto allocation_bytes =
    buffer_params.count * buffer_params.spacing_bytes;

  void* memory = allocate_virtual_memory(allocation_bytes);
  if (memory == nullptr) {
    std::cerr << std::format(
      "Virtual allocation of {} bytes failed\n", allocation_bytes);
    return std::nullopt;
  }

  buffer_t buffer{
    .memory = static_cast<std::byte*>(memory),
    .params = buffer_params,
    .backing_bytes = allocation_bytes};

  return buffer;
}

void destroy_buffer(buffer_t& buffer) {
  if (buffer.memory != nullptr) {
    deallocate_memory(buffer.memory, buffer.backing_bytes);
    buffer.memory = nullptr;
  }
  buffer.params = {};
  buffer.backing_bytes = 0;
}

const Node* configure_traversal_order(
  buffer_t& buffer, const size_t count, std::span<const size_t> indices) {
  assert(count > 0);
  assert(count <= buffer.params.count);
  for (size_t i = 0; i < count; ++i) {
    const size_t current = indices[i];
    const size_t next = indices[(i + 1) % count];
    type_at<Node>(buffer, current)->next = type_at<Node>(buffer, next);
  }
  return type_at<Node>(buffer, indices[0]);
}

constexpr size_t UNROLL_FACTOR = 4;
NOINLINE double time_chase(const Node* node, const size_t loads) {
  const size_t iterations = (loads + (UNROLL_FACTOR - 1)) / UNROLL_FACTOR;
  const auto start = std::chrono::steady_clock::now();
  node = chase(node, iterations);
  do_not_optimize(node);
  const auto end = std::chrono::steady_clock::now();
  const double elapsed_ns =
    std::chrono::duration<double, std::nano>(end - start).count();
  return elapsed_ns / static_cast<double>(iterations * UNROLL_FACTOR);
}

double measure_repeated(const Node* node, const size_t repeats) {
  const double pilot_ns = time_chase(node, 1'000'000);
  constexpr double target_ns = 50e6;
  const size_t timed_loads = std::clamp<size_t>(
    static_cast<size_t>(target_ns / pilot_ns), 1'000'000, 100'000'000);
  double best_ns_per_load = (std::numeric_limits<double>::max)();
  for (size_t repeat = 0; repeat < repeats; ++repeat) {
    best_ns_per_load =
      (std::min)(best_ns_per_load, time_chase(node, timed_loads));
  }
  return best_ns_per_load;
}

std::vector<size_t> generate_memory_sizes_bytes(size_t begin, size_t end) {
  begin = (std::max)(static_cast<size_t>(10), begin);
  end = (std::min)(static_cast<size_t>(30), end);
  assert(begin <= end);
  std::vector<size_t> memory_sizes((end - begin) + 1);
  for (size_t i = begin; i <= end; i++) {
    memory_sizes[i - begin] = 1 << i;
  }
  return memory_sizes;
}
