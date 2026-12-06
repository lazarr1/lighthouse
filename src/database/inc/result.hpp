#pragma once

#include <expected>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace db {

enum class DbErrc {
  InvalidArgument,
  FailedPrecondition,
  NotSupported,
  CannotOpen,
  Busy,
  ConstraintViolation,
  ReadOnly,
  Internal,
};

struct DbError {
  DbErrc code;
  std::string context = {};
  std::string message = {};
  std::optional<int> nativeCode = std::nullopt;
};

template <typename T> using Result = std::expected<T, DbError>;

constexpr std::string_view toString(DbErrc code) noexcept {
  switch (code) {
  case DbErrc::InvalidArgument:     return "invalid argument";
  case DbErrc::FailedPrecondition:  return "failed precondition";
  case DbErrc::NotSupported:        return "not supported";
  case DbErrc::CannotOpen:          return "cannot open database";
  case DbErrc::Busy:                return "database busy";
  case DbErrc::ConstraintViolation: return "constraint violation";
  case DbErrc::ReadOnly:            return "database is read-only";
  case DbErrc::Internal:            return "internal error";
  }
  return "unknown error";
}

inline std::string describe(const DbError &error) {
  std::string out;
  if (!error.context.empty()) {
    out += error.context;
    out += ": ";
  }
  out += error.message.empty() ? toString(error.code) : error.message;
  if (error.nativeCode) {
    out += " (native code ";
    out += std::to_string(*error.nativeCode);
    out += ")";
  }
  return out;
}

inline std::unexpected<DbError> fail(DbErrc code, std::string context,
                                     std::string message = {}) {
  return std::unexpected(DbError{.code = code,
                                 .context = std::move(context),
                                 .message = std::move(message)});
}

inline std::unexpected<DbError> fail(DbError error) {
  return std::unexpected(std::move(error));
}

} // namespace db

#define DB_TRY(var, expr)                                                      \
  auto var##_result_ = (expr);                                                 \
  if (!var##_result_)                                                          \
    return std::unexpected(std::move(var##_result_).error());                  \
  auto var = std::move(*var##_result_)
