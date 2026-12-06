#include <sqlite3.h>

#include <memory>

#include "i_connection.hpp"
#include "sqlite_connection.hpp"
#include "sqlite_util.hpp"

namespace db {
namespace {

struct SqliteStatementCloser {
  void operator()(sqlite3_stmt *statement) const noexcept {
    if (statement) {
      sqlite3_finalize(statement);
    }
  }
};

using SqliteStatement = std::unique_ptr<sqlite3_stmt, SqliteStatementCloser>;

Result<value> readColumn(sqlite3_stmt *statement, const int column) {
  switch (sqlite3_column_type(statement, column)) {
  case SQLITE_NULL:
    return value{std::monostate{}};
  case SQLITE_INTEGER:
    return value{
        static_cast<std::int64_t>(sqlite3_column_int64(statement, column))};
  case SQLITE_FLOAT:
    return value{sqlite3_column_double(statement, column)};
  case SQLITE_TEXT: {
    const auto *text =
        reinterpret_cast<const char *>(sqlite3_column_text(statement, column));
    return value{std::string(text ? text : "")};
  }
  default:
    return fail(DbErrc::NotSupported, "read column",
                "BLOB columns are not supported");
  }
}

} // namespace

SqliteConnection::SqliteConnection(SqliteHandle db)
    : db_(std::move(db)), transactionMode_(TransactionMode::ReadOnly) {}

Result<void> SqliteConnection::beginTransaction(TransactionMode mode) {
  if (!sqlite3_get_autocommit(db_.get())) {
    return fail(DbErrc::FailedPrecondition, "begin transaction",
                "transaction already started");
  }

  const char *sql = nullptr;
  switch (mode) {
  case TransactionMode::ReadOnly:
    sql = "BEGIN DEFERRED;";
    break;
  case TransactionMode::ReadWrite:
    sql = "BEGIN IMMEDIATE;";
    break;
  default:
    return fail(DbErrc::InvalidArgument, "begin transaction",
                "unknown transaction mode");
  }

  if (auto begun = exec(db_.get(), sql, "begin transaction"); !begun) {
    return begun;
  }

  transactionMode_ = mode;
  return {};
}

Result<void> SqliteConnection::commit() {
  if (sqlite3_get_autocommit(db_.get())) {
    return fail(DbErrc::FailedPrecondition, "commit",
                "no transaction present");
  }
  return exec(db_.get(), "COMMIT;", "commit");
}

Result<void> SqliteConnection::rollback() {
  if (sqlite3_get_autocommit(db_.get())) {
    return fail(DbErrc::FailedPrecondition, "rollback",
                "no transaction present");
  }
  // TODO: transactions with savepoints
  return exec(db_.get(), "ROLLBACK;", "rollback");
}

Result<QueryPage> SqliteConnection::execute(Command cmd) {
  sqlite3_stmt *rawStatement = nullptr;
  const int prepareResult = sqlite3_prepare_v2(db_.get(), cmd.command.c_str(),
                                               -1, &rawStatement, nullptr);
  SqliteStatement statement(rawStatement);

  if (prepareResult != SQLITE_OK) {
    return fail(sqliteError(db_.get(), "execute", prepareResult));
  }

  if (!statement) {
    return QueryPage();
  }

  const int columnCount = sqlite3_column_count(statement.get());
  QueryPage page;
  if (columnCount > 0) {
    page.columns.reserve(static_cast<std::size_t>(columnCount));
    for (int column = 0; column < columnCount; ++column) {
      page.columns.push_back(static_cast<columnId>(column));
    }
  }

  rowId resultRowId = 0;
  for (;;) {
    const int stepResult = sqlite3_step(statement.get());
    if (stepResult == SQLITE_DONE) {
      return page;
    }
    if (stepResult != SQLITE_ROW) {
      return fail(sqliteError(db_.get(), "execute", stepResult));
    }

    row resultRow{.id = resultRowId++, .values = {}};
    resultRow.values.reserve(static_cast<std::size_t>(columnCount));
    for (int column = 0; column < columnCount; ++column) {
      DB_TRY(columnValue, readColumn(statement.get(), column));
      resultRow.values.push_back(std::move(columnValue));
    }
    page.rows.push_back(std::move(resultRow));
  }
}

// AsyncResult<QueryPage> SqliteConnection::query(QuerySpec spec) {}

}; // namespace db
