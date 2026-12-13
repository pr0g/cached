#include "args.h"

#include <charconv>
#include <format>
#include <iostream>

struct command_line_arg_value_t {
  const char* begin;
  const char* end;
};

std::optional<command_line_arg_value_t> value_after_space(
  int argc, char** argv, char** setting_it) {
  if (setting_it == argv + argc) {
    std::cerr << std::format("Required argument {} missing\n", *setting_it);
    return std::nullopt;
  }

  auto setting_value_it = std::next(setting_it);
  if (setting_value_it == argv + argc) {
    std::cerr << std::format(
      "No value provided for {} argument\n", *setting_it);
    return std::nullopt;
  }

  const auto value_end = *setting_value_it + std::strlen(*setting_value_it);
  return std::make_optional<command_line_arg_value_t>(
    command_line_arg_value_t{.begin = *setting_value_it, .end = value_end});
}

std::optional<command_line_arg_value_t> parse_argument(
  int argc, char** argv, const char* setting) {
  for (int i = 1; i < argc; i++) {
    const char* argument = argv[i];
    const auto setting_size = std::strlen(setting);
    if (std::strncmp(argument, setting, setting_size) == 0) {
      const auto argument_size = std::strlen(argument);
      if (setting_size == argument_size) {
        return value_after_space(argc, argv, argv + i);
      } else if (
        argument_size > setting_size && argument[setting_size] == '=') {
        return std::make_optional<command_line_arg_value_t>(
          command_line_arg_value_t{
            .begin = argument + setting_size + 1,
            .end = argument + argument_size});
      }
    }
  }
  return std::nullopt;
}

std::optional<size_t> parse_numeric_argument(
  int argc, char** argv, const char* setting) {
  return parse_argument(argc, argv, setting)
    .and_then([setting](const auto& value_str) -> std::optional<size_t> {
      size_t number;
      auto [ptr, ec] = std::from_chars(value_str.begin, value_str.end, number);
      if (ec != std::errc() || ptr != value_str.end) {
        std::cerr << std::format("Invalid value for {}\n", setting);
        return std::nullopt;
      }
      return number;
    });
}

std::optional<std::string_view> parse_string_argument(
  int argc, char** argv, const char* setting) {
  return parse_argument(argc, argv, setting)
    .and_then(
      [](const command_line_arg_value_t& command_line_arg_value)
        -> std::optional<std::string_view> {
        const auto argument = std::string_view(
          command_line_arg_value.begin, command_line_arg_value.end);
        if (!argument.empty()) {
          return argument;
        }
        return std::nullopt;
      });
}
