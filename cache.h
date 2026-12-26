#ifndef INCLUDED_CACHE_H
#define INCLUDED_CACHE_H

#include <cassert>
#include <cstddef>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <string_view>
#include <type_traits>
#include <vector>

struct Node {
  Node* next;
};

struct buffer_t {
  std::byte* memory = nullptr;
  size_t node_count = 0;
  size_t backing_bytes = 0;
  size_t node_step_bytes = 0;
  size_t node_spacing_bytes = 0;
};

struct buffer_params_t {
  size_t node_count = 0;
  size_t node_step_bytes = 0;
  size_t node_spacing_bytes = 0;
};

enum class traversal_e {
  sequential,
  random,
};

std::optional<buffer_t> create_buffer(buffer_params_t buffer_params);
void destroy_buffer(buffer_t& buffer);
bool buffer_params_valid(const buffer_params_t& buffer_params);

template<typename T>
T* type_at(buffer_t& buffer, size_t index);
void* node_storage(buffer_t& buffer, const size_t index);
// Returns the byte offset into a 'node' (used to avoid all reads of a 'node'
// landing on the same cache line)
size_t node_step_offset(const buffer_t& buffer, size_t index);
const Node* configure_traversal_order(
  buffer_t& buffer, size_t node_count, std::span<const size_t> indices);

double time_chase(const Node* node, size_t loads);
double measure_repeated(const Node* node, size_t repeats);

std::optional<traversal_e> traversal_from_arg(std::string_view traversal);
std::optional<traversal_e> traversal_arg_helper(int argc, char** argv);

std::vector<size_t> build_indices(size_t node_count, traversal_e traversal);
void shuffle_indices(std::span<size_t> indices);

std::vector<size_t> generate_memory_sizes_bytes(size_t begin, size_t end);

template<typename T>
T* type_at(buffer_t& buffer, const size_t index) {
  assert(index < buffer.node_count);
  return std::launder(static_cast<T*>(node_storage(buffer, index)));
}

template<typename T>
void construct_all(buffer_t& buffer) {
  // Explicitly construct each type at the location we're going to use.
  for (size_t i = 0; i < buffer.node_count; ++i) {
    std::construct_at<T>(static_cast<T*>(node_storage(buffer, i)));
  }
}

template<typename T>
void destruct_all(buffer_t& buffer) {
  for (size_t i = 0; i < buffer.node_count; ++i) {
    std::destroy_at(type_at<T>(buffer, i));
  }
}

#endif // INCLUDED_CACHE_H
