#!/bin/bash
# First start of the db container: databases plus the trinity user with the password from .env (DB_PASSWORD).
# The other .sql files in this directory (auth, characters, playerbot, world, hotfixes) run after this,
# in alphabetical order, as root.
set -euo pipefail

if [ -z "${DB_PASSWORD:-}" ]; then
    echo "ERROR: DB_PASSWORD is not set (see .env)" >&2
    exit 1
fi

# No backticks in the SQL on purpose: this heredoc is unquoted (it expands ${DB_PASSWORD}), and bash would
# treat backticks as command substitution. None of these identifiers is a reserved word.
mysql --protocol=socket -uroot -p"${MYSQL_ROOT_PASSWORD}" <<SQL
CREATE DATABASE IF NOT EXISTS world      DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
CREATE DATABASE IF NOT EXISTS hotfixes   DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
CREATE DATABASE IF NOT EXISTS auth       DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
CREATE DATABASE IF NOT EXISTS characters DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;
CREATE DATABASE IF NOT EXISTS playerbot  DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_general_ci;

CREATE USER IF NOT EXISTS 'trinity'@'%' IDENTIFIED BY '${DB_PASSWORD}';
ALTER USER 'trinity'@'%' IDENTIFIED BY '${DB_PASSWORD}';
GRANT ALL PRIVILEGES ON world.*      TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON hotfixes.*   TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON auth.*       TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON characters.* TO 'trinity'@'%';
GRANT ALL PRIVILEGES ON playerbot.*  TO 'trinity'@'%';
FLUSH PRIVILEGES;
SQL

echo "[db-init] databases and the trinity user are ready"
