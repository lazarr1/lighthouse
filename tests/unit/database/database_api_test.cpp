#include <memory>

#include <gtest/gtest.h>

#include "sqlite_database.hpp"

namespace {

std::unique_ptr<db::iConnection> openInMemoryConnection() {
  db::SqliteDatabase database(
      {.path = ":memory:", .openMode = db::OpenMode::ReadWriteCreate});
  auto connection = database.open();

  EXPECT_TRUE(connection.has_value());
  return connection ? std::move(*connection) : nullptr;
}

TEST(SqliteDatabaseTest, OpensInMemoryConnection) {
  auto connection = openInMemoryConnection();

  ASSERT_NE(connection, nullptr);
}

TEST(SqliteConnectionTest, BeginsReadWriteTransactionAndCommits) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  EXPECT_TRUE(connection->beginTransaction(db::TransactionMode::ReadWrite).has_value());
  EXPECT_TRUE(connection->commit().has_value());
}

TEST(SqliteConnectionTest, BeginsReadOnlyTransactionAndRollsBack) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  EXPECT_TRUE(connection->beginTransaction(db::TransactionMode::ReadOnly).has_value());
  EXPECT_TRUE(connection->rollback().has_value());
}

TEST(SqliteConnectionTest, RejectsSecondTransactionWhileOneIsActive) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);
  ASSERT_TRUE(connection->beginTransaction(db::TransactionMode::ReadOnly).has_value());

  const auto result = connection->beginTransaction(db::TransactionMode::ReadWrite);

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, db::DbErrc::FailedPrecondition);
  EXPECT_EQ(result.error().message, "transaction already started");
  EXPECT_TRUE(connection->rollback().has_value());
}

TEST(SqliteConnectionTest, RejectsCommitAndRollbackWithoutTransaction) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  const auto commit = connection->commit();
  const auto rollback = connection->rollback();

  ASSERT_FALSE(commit.has_value());
  EXPECT_EQ(commit.error().code, db::DbErrc::FailedPrecondition);
  EXPECT_EQ(commit.error().context, "commit");
  ASSERT_FALSE(rollback.has_value());
  EXPECT_EQ(rollback.error().code, db::DbErrc::FailedPrecondition);
  EXPECT_EQ(rollback.error().context, "rollback");
}

TEST(SqliteConnectionTest, RejectsInvalidTransactionMode) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  const auto result =
      connection->beginTransaction(static_cast<db::TransactionMode>(-1));

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, db::DbErrc::InvalidArgument);
}

TEST(SqliteConnectionTest, ResetsTransactionStateAfterCommitAndRollback) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  ASSERT_TRUE(connection->beginTransaction(db::TransactionMode::ReadWrite).has_value());
  ASSERT_TRUE(connection->commit().has_value());
  ASSERT_TRUE(connection->beginTransaction(db::TransactionMode::ReadOnly).has_value());
  EXPECT_TRUE(connection->rollback().has_value());
}

TEST(SqliteConnectionTest, ExecutesCommandsAndReturnsResultRows) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  EXPECT_TRUE(
      connection->execute({.command = "CREATE TABLE data (id INTEGER, name TEXT);"}).has_value());
  EXPECT_TRUE(connection->execute({.command = "INSERT INTO data VALUES (7, 'Ada');"}).has_value());

  const auto result = connection->execute({.command = "SELECT id, name FROM data;"});
  ASSERT_TRUE(result.has_value());
  const auto &page = *result;
  ASSERT_EQ(page.columns.size(), 2U);
  ASSERT_EQ(page.rows.size(), 1U);
  EXPECT_EQ(std::get<std::int64_t>(page.rows[0].values[0]), 7);
  EXPECT_EQ(std::get<std::string>(page.rows[0].values[1]), "Ada");
}

TEST(SqliteConnectionTest, ReportsInvalidCommands) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  const auto result = connection->execute({.command = "not valid sql"});

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, db::DbErrc::InvalidArgument);
  EXPECT_EQ(result.error().context, "execute");
  EXPECT_TRUE(result.error().nativeCode.has_value());
  EXPECT_FALSE(result.error().message.empty());
}

TEST(SqliteConnectionTest, MapsConstraintFailuresToBackendNeutralCode) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);
  ASSERT_TRUE(
      connection->execute({.command = "CREATE TABLE t (id INTEGER PRIMARY KEY);"}).has_value());
  ASSERT_TRUE(connection->execute({.command = "INSERT INTO t VALUES (1);"}).has_value());

  const auto result = connection->execute({.command = "INSERT INTO t VALUES (1);"});

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, db::DbErrc::ConstraintViolation);
}

TEST(SqliteConnectionTest, ReportsUnsupportedColumnTypeWithDescription) {
  auto connection = openInMemoryConnection();
  ASSERT_NE(connection, nullptr);

  const auto result = connection->execute({.command = "SELECT x'00';"});

  ASSERT_FALSE(result.has_value());
  EXPECT_EQ(result.error().code, db::DbErrc::NotSupported);
  EXPECT_FALSE(result.error().nativeCode.has_value());
  EXPECT_EQ(db::describe(result.error()), "read column: BLOB columns are not supported");
}

TEST(DbErrorTest, DescribeIsNeverEmpty) {
  EXPECT_EQ(db::describe(db::DbError{.code = db::DbErrc::Busy}), "database busy");
  EXPECT_EQ(db::describe(db::DbError{.code = db::DbErrc::InvalidArgument,
                                     .context = "execute",
                                     .message = "near \"x\": syntax error",
                                     .nativeCode = 1}),
            "execute: near \"x\": syntax error (native code 1)");
}

TEST(ValueTest, ToStringHandlesEveryAlternative) {
  EXPECT_EQ(db::toString(db::value{}), "NULL");
  EXPECT_EQ(db::toString(db::value{std::string("Ada")}), "Ada");
  EXPECT_EQ(db::toString(db::value{std::int64_t{7}}), "7");
  EXPECT_EQ(db::toString(db::value{3.5}), "3.5");
  EXPECT_EQ(db::toString(db::value{true}), "true");
}

} // namespace
