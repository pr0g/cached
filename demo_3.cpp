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
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n"
      "{:4}{:<25}{}\n",
      "", "--node-size", "The 'logical' size of each node", "",
      "--cache-line-size", "Cache line size to place each 'logical' node on",
      "", "--page-size", "Page size (bytes)", "", "--repeats",
      "Number of times to run each test (best/minimum is returned)", "",
      "--traversal", "Traversal order (sequential, random)");
    return 0;
  }

  const auto node_size_bytes =
    parse_numeric_argument(argc, argv, "--node-size").value_or(128);
  const auto cache_line_size_bytes =
    parse_numeric_argument(argc, argv, "--cache-line-size").value_or(128);
  const auto page_size_bytes =
    parse_numeric_argument(argc, argv, "--page-size").value_or(16384);
  const auto repeats =
    parse_numeric_argument(argc, argv, "--repeats").value_or(5);
  const auto traversal = traversal_arg_helper(argc, argv);
  if (!traversal.has_value()) {
    return 1;
  }

  for (const auto logical_working_set : generate_memory_sizes_bytes(10, 25)) {
    const size_t node_count = logical_working_set / node_size_bytes;

    // normal layout: one logical node per cache line.
    auto cache_line_buffer = create_buffer(
      buffer_params_t{
        .node_count = node_count,
        .node_step_bytes = 0,
        .node_spacing_bytes = cache_line_size_bytes});

    // TLB-stressing layout: same number of logical nodes, but one node per VM
    // page.
    auto page_buffer = create_buffer(
      buffer_params_t{
        .node_count = node_count,
        .node_step_bytes = cache_line_size_bytes,
        .node_spacing_bytes = page_size_bytes});

    if (!cache_line_buffer || !page_buffer) {
      if (cache_line_buffer) {
        destroy_buffer(*cache_line_buffer);
      }
      if (page_buffer) {
        destroy_buffer(*page_buffer);
      }
      continue;
    }

    construct_all<Node>(*cache_line_buffer);
    construct_all<Node>(*page_buffer);

    const std::vector<size_t> indices = build_indices(node_count, *traversal);

    const auto* start_line =
      configure_traversal_order(*cache_line_buffer, node_count, indices);
    const auto* start_page =
      configure_traversal_order(*page_buffer, node_count, indices);

    const double cache_line_ns = measure_repeated(start_line, repeats);
    const double page_ns = measure_repeated(start_page, repeats);

    std::cout << std::format(
      "logical size {:10}, "
      "nodes {:8}, "
      "cache-line {:10.4f} ns, "
      "page-spaced {:10.4f} ns, "
      "page mapping {:12} bytes\n",
      logical_working_set, node_count, cache_line_ns, page_ns,
      page_buffer->backing_bytes);

    destruct_all<Node>(*cache_line_buffer);
    destroy_buffer(*cache_line_buffer);
    destruct_all<Node>(*page_buffer);
    destroy_buffer(*page_buffer);
  }
}
