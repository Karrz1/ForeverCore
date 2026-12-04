#!/usr/bin/env bash
# Prepares docker/db/init: auth/characters/playerbot schemas from upstream plus world/hotfixes from the
# official ForeverCore database release (TDB_full_forever_*.7z).
#
#   Linux/macOS:  bash docker/scripts/fetch-db.sh
#   Windows:      powershell -File docker/scripts/fetch-db.ps1      (same thing inside a container)
#
# Needs: curl, 7z (p7zip). Safe to run again.
set -euo pipefail

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
OUT="${OUT:-$ROOT/docker/db/init}"
UPSTREAM_REPO="${UPSTREAM_REPO:-Karrz1/ForeverCore}"
UPSTREAM_REF="${UPSTREAM_REF:-forever-bots}"
API="https://api.github.com/repos/$UPSTREAM_REPO"
RAW="https://raw.githubusercontent.com/$UPSTREAM_REPO/$UPSTREAM_REF/sql"

mkdir -p "$OUT"
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT

say() { printf '\033[36m==> %s\033[0m\n' "$*"; }
# GitHub JSON puts a space after the colon: "tag_name": "value"
json_value() { sed -n 's/.*"'"$1"'": *"\([^"]*\)".*/\1/p' | head -1; }

say "Looking for the latest database release (forever-tdb-*)"
tag=$(curl -fsSL "$API/releases?per_page=50" | tr ',' '\n' | grep '"tag_name"' | grep -o '"forever-tdb-[^"]*"' | tr -d '"' | head -1)
[ -n "${tag:-}" ] || { echo "no forever-tdb-* release found in $UPSTREAM_REPO" >&2; exit 1; }
echo "    release: $tag"

url=$(curl -fsSL "$API/releases/tags/$tag" | tr ',' '\n' | grep '"browser_download_url"' | grep -o '"https[^"]*TDB_full_forever[^"]*\.7z"' | tr -d '"' | head -1)
[ -n "${url:-}" ] || { echo "no TDB_full_forever*.7z asset in $tag" >&2; exit 1; }

say "Downloading $(basename "$url")"
curl -fL --retry 3 -o "$TMP/tdb.7z" "$url"
7z x -y -o"$TMP/x" "$TMP/tdb.7z" >/dev/null

world=$(ls "$TMP"/x/TDB_full_world_*.sql 2>/dev/null | head -1 || true)
hotfix=$(ls "$TMP"/x/TDB_full_hotfixes_*.sql 2>/dev/null | head -1 || true)
[ -n "${world:-}" ] && [ -n "${hotfix:-}" ] || { echo "the archive has no TDB_full_world/hotfixes .sql" >&2; exit 1; }

say "world.sql / hotfixes.sql"
{ echo 'USE `world`;';    cat "$world";  } > "$OUT/20-world.sql"
{ echo 'USE `hotfixes`;'; cat "$hotfix"; } > "$OUT/30-hotfixes.sql"

say "auth and characters schemas from $UPSTREAM_REPO@$UPSTREAM_REF"
curl -fsSL "$RAW/base/auth_database.sql"       | { echo 'USE `auth`;';       cat; } > "$OUT/05-auth.sql"
curl -fsSL "$RAW/base/characters_database.sql" | { echo 'USE `characters`;'; cat; } > "$OUT/06-characters.sql"

say "Shared bot database (playerbot_shared)"
curl -fsSL "$RAW/playerbot_shared/playerbot_shared_schema.sql" | { echo 'USE `playerbot`;'; cat; } > "$OUT/10-playerbot-schema.sql"
curl -fsSL "$RAW/playerbot_shared/playerbot_shared_data.sql"   | { echo 'USE `playerbot`;'; cat; } > "$OUT/11-playerbot-data.sql"

say "Done:"
ls -lh "$OUT"
echo
echo "Next:  docker compose up -d   (the first start imports the databases, 20-40 minutes)"
