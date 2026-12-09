#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace db {

using value = std::variant<std::monostate, // SQL NULL
                           std::string, std::int64_t, double, bool
                           // Timestamp
                           >;

std::string toString(const value &v);

} // namespace db
