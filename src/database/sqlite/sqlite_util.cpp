#include "sqlite_util.hpp"

namespace db {
DbError sqliteError(sqlite3 *db, DbErrorCode code, int rc) {
  return DbError(code, rc, sqlite3_errmsg(db));
}

Result<void> exec(sqlite3 *db, const char *sql, DbErrorCode onFailure) {
  if (int rc = sqlite3_exec(db, sql, nullptr, nullptr, nullptr);
      rc != SQLITE_OK)
    return std::unexpected(sqliteError(db, onFailure, rc));
  return {};
}
}; // namespace db
