#include "sqlite_util.hpp"

namespace db {
namespace {

DbErrc toErrc(int rc) {
  switch (rc & 0xff) {
  case SQLITE_ERROR:
    return DbErrc::InvalidArgument;
  case SQLITE_BUSY:
  case SQLITE_LOCKED:
    return DbErrc::Busy;
  case SQLITE_CONSTRAINT:
    return DbErrc::ConstraintViolation;
  case SQLITE_READONLY:
    return DbErrc::ReadOnly;
  case SQLITE_CANTOPEN:
  case SQLITE_NOTADB:
    return DbErrc::CannotOpen;
  default:
    return DbErrc::Internal;
  }
}

} // namespace

DbError sqliteError(sqlite3 *db, std::string context, int rc) {
  return DbError{
      .code = toErrc(rc),
      .context = std::move(context),
      .message = db ? sqlite3_errmsg(db) : sqlite3_errstr(rc),
      .nativeCode = rc,
  };
}

Result<void> exec(sqlite3 *db, const char *sql, std::string context) {
  if (int rc = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
      rc != SQLITE_OK) {
    return fail(sqliteError(db, std::move(context), rc));
  }
  return {};
}

} // namespace db
