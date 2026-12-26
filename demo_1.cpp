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
      "{:4}{:<15}{}\n",
      "", "--spacing", "Spacing between each allocation", "", "--repeats",
      "Number of times to run each test (best/minimum is returned)", "",
      "--traversal", "Traversal order (sequential, random)");
    return 0;
  }

  const auto spacing_bytes =
    parse_numeric_argument(argc, argv, "--spacing").value_or(8);
  const auto repeats =
    parse_numeric_argument(argc, argv, "--repeats").value_or(5);
  const auto traversal = traversal_arg_helper(argc, argv);
  if (!traversal.has_value()) {
    return 1;
  }

  std::cout << std::format("spacing (bytes): {}\n", spacing_bytes);
  for (const auto memory_size_bytes : generate_memory_sizes_bytes(10, 30)) {
    const size_t count = memory_size_bytes / spacing_bytes;

    auto buffer = create_buffer(
      buffer_params_t{
        .node_count = count,
        .node_step_bytes = 0,
        .node_spacing_bytes = spacing_bytes});
    if (!buffer) {
      continue;
    }

    construct_all<Node>(*buffer);

    const std::vector<size_t> indices =
      build_indices(buffer->node_count, *traversal);

    const auto* start =
      configure_traversal_order(*buffer, buffer->node_count, indices);

    const double time_ns = measure_repeated(start, repeats);

    std::cout << std::format(
      "avg time per element (ns): {:10.4f}, "
      "pointer count: {:10}, "
      "memory size: {:10}, "
      "power: {:2}\n",
      time_ns, buffer->node_count, memory_size_bytes,
      std::log2(memory_size_bytes));

    destruct_all<Node>(*buffer);
    destroy_buffer(*buffer);
  }
  return 0;
}
