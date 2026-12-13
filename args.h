#ifndef INCLUDED_ARGS_H
#define INCLUDED_ARGS_H

#include <cstddef>
#include <optional>
#include <string_view>

enum class traversal_e;

std::optional<size_t> parse_numeric_argument(
  int argc, char** argv, const char* setting);

std::optional<std::string_view> parse_string_argument(
  int argc, char** argv, const char* setting);

#endif // INCLUDED_ARGS_H
