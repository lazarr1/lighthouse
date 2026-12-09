#include "value.hpp"

#include <format>

namespace db {
namespace {

template <class... Fs> struct overloaded : Fs... {
  using Fs::operator()...;
};

} // namespace

std::string toString(const value &v) {
  return std::visit(
      overloaded{
          [](std::monostate) { return std::string("NULL"); },
          [](const std::string &s) { return s; },
          [](std::int64_t i) { return std::to_string(i); },
          [](double d) { return std::format("{}", d); },
          [](bool b) { return std::string(b ? "true" : "false"); },
      },
      v);
}

} // namespace db
