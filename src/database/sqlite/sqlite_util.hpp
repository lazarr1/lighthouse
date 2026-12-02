#pragma once

#include <sqlite3.h>

#include "result.hpp"

namespace db {
DbError sqliteError(sqlite3 *db, DbErrorCode code, int rc);
Result<void> exec(sqlite3 *db, const char *sql, DbErrorCode onFailure);

} // namespace db
