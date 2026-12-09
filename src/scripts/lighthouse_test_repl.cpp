#include "query.hpp"
#include "sqlite_database.hpp"
#include "sqlite_connection.hpp"
#include <iostream>
#include <string>

int main(int argc, char *argv[]) {

  if (argc < 2) {
    std::cout << "Usage: " << argv[0] << " <database_path>" << std::endl;

    return 1;
  }

  db::SqliteConfig conf(argv[1]);

  std::string line;

  db::SqliteDatabase database(conf);
  auto result = database.open();

  if (!result) {
    std::cout << "failed to open connection for db: " << argv[1] << std::endl;
    exit(2);
  }

  auto connection = std::move(*result);

  while (std::getline(std::cin, line)) {

    db::Command command(line);
    auto resp = connection->execute(command);
    if (!resp) {
      std::cout << db::describe(resp.error()) << std::endl;
      continue;
    }

    for (const auto &row : resp->rows) {
      for (const db::value &val : row.values) {
        std::cout << db::toString(val) << std::endl;
      }
    }
  }
}
