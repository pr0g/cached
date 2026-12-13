#ifndef INCLUDED_CACHE_H
#define INCLUDED_CACHE_H

#include <cstddef>
#include <optional>
#include <span>
#include <vector>
#include <string_view>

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

Node* node_at(buffer_t& buffer, size_t index);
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

#endif // INCLUDED_CACHE_H
