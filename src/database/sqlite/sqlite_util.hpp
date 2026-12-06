#pragma once

#include <sqlite3.h>

#include <string>

#include "result.hpp"

namespace db {
DbError sqliteError(sqlite3 *db, std::string context, int rc);
Result<void> exec(sqlite3 *db, const char *sql, std::string context);

} // namespace db
