#include "args.h"
#include "cache.h"

#include <format>
#include <iostream>
#include <numeric>

int main(int argc, char** argv) {
  if (
    const auto help = std::find_if(
      argv, argv + argc,
      [](const char* arg) { return strcmp(arg, "-h") == 0; });
    help != argv + argc) {
    std::cout << std::format(
      "ARGS:\n"
      "{:4}{:<15}{}\n"
      "{:4}{:<15}{}\n"
      "{:4}{:<15}{}\n"
      "{:4}{:<15}{}\n",
      "", "--page-size", "Page size (bytes)", "", "--repeats",
      "Number of times to run each test (best/minimum is returned)", "",
      "--count", "Number of allocations to make in the same cache set", "",
      "--traversal", "Traversal order (sequential, random)");
    return 0;
  }

  const auto page_size_bytes =
    parse_numeric_argument(argc, argv, "--page-size").value_or(16384);
  const auto repeats =
    parse_numeric_argument(argc, argv, "--repeats").value_or(5);
  const auto count = parse_numeric_argument(argc, argv, "--count").value_or(16);
  const auto traversal = traversal_arg_helper(argc, argv);
  if (!traversal.has_value()) {
    return 1;
  }

  auto buffer = create_buffer(
    buffer_params_t{
      .node_count = count, .node_spacing_bytes = page_size_bytes});
  if (!buffer) {
    return 1;
  }

  construct_all<Node>(*buffer);

  const std::vector<size_t> indices =
    build_indices(buffer->node_count, *traversal);

  for (size_t node_count = 1; node_count <= buffer->node_count; ++node_count) {
    const auto* start = configure_traversal_order(*buffer, node_count, indices);
    const double time_ns = measure_repeated(start, repeats);
    std::cout << std::format("{:^12}{:^18.2f}\n", node_count, time_ns);
  }

  destruct_all<Node>(*buffer);
  destroy_buffer(*buffer);

  return 0;
}
