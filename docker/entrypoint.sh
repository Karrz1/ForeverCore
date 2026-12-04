#!/usr/bin/env bash
# First-run configuration for the ForeverCore containers.
# Copies the stock .conf.dist files into the mounted /etc/forever on the first start and points them at the
# docker network (db), /data, /logs and /certs. Safe to run on every start: every key it owns is set in place,
# never appended twice (a duplicate key makes the core refuse to start).
set -euo pipefail

CONF_DIR=${CONF_DIR:-/etc/forever}
ETC_DIR=${ETC_DIR:-/opt/forever/etc}
DB_HOST=${DB_HOST:-db}
DB_PORT=${DB_PORT:-3306}
DB_USER=${DB_USER:-trinity}
DB_PASSWORD=${DB_PASSWORD:-trinity}
# Extra Forever client builds this server accepts besides the realm's own build.
# 71139 has no known auth key, hence Network.SkipBuildAuthKeyCheck = 1 below.
ACCEPT_BUILDS=${ACCEPT_BUILDS:-71139}

mkdir -p "$CONF_DIR" /logs /data

# set_key <file> <key> <value>: set the key exactly once (a duplicate key makes the core refuse to start).
# Commented lines are left alone; if the key appears more than once, the extra lines are dropped.
set_key() {
    local file=$1 key=$2 value=$3
    awk -v k="$key" -v v="$value" '
        /^[ \t]*#/ || /^[ \t]*$/ { print; next }
        {
            line = $0
            i = index(line, "=")
            if (i > 0) {
                kk = substr(line, 1, i - 1)
                gsub(/^[ \t]+|[ \t]+$/, "", kk)
                if (kk == k) { if (!done) { print k " = " v; done = 1 } ; next }
            }
            print line
        }
        END { if (!done) print k " = " v }
    ' "$file" > "$file.tmp" && mv "$file.tmp" "$file"
}

configure_worldserver() {
W="$CONF_DIR/worldserver.conf"
if [ ! -f "$W" ]; then
    echo "[entrypoint] writing $W from worldserver.conf.dist"
    cp "$ETC_DIR/worldserver.conf.dist" "$W"
fi
set_key "$W" DataDir '/data'
set_key "$W" SourceDirectory '/src'
set_key "$W" LogsDir '/logs'
set_key "$W" RealmID '70'
set_key "$W" BindIP '"0.0.0.0"'
set_key "$W" Expansion '0'
set_key "$W" Network.SkipBuildAuthKeyCheck '1'
set_key "$W" Network.EnterEncryptedModeRegionGroup '8'
set_key "$W" Realm.AlsoAcceptBuilds "\"$ACCEPT_BUILDS\""
set_key "$W" LoginDatabaseInfo "\"$DB_HOST;$DB_PORT;$DB_USER;$DB_PASSWORD;auth\""
set_key "$W" WorldDatabaseInfo "\"$DB_HOST;$DB_PORT;$DB_USER;$DB_PASSWORD;world\""
set_key "$W" CharacterDatabaseInfo "\"$DB_HOST;$DB_PORT;$DB_USER;$DB_PASSWORD;characters\""
set_key "$W" HotfixDatabaseInfo "\"$DB_HOST;$DB_PORT;$DB_USER;$DB_PASSWORD;hotfixes\""
}


configure_bnetserver() {
B="$CONF_DIR/bnetserver.conf"
if [ ! -f "$B" ]; then
    echo "[entrypoint] writing $B from bnetserver.conf.dist"
    cp "$ETC_DIR/bnetserver.conf.dist" "$B"
fi
set_key "$B" BindIP '"0.0.0.0"'
set_key "$B" CertificatesFile '"/certs/chain.pem"'
set_key "$B" PrivateKeyFile '"/certs/server.key"'
set_key "$B" LoginREST.ExternalAddress '"trinity.actual.battle.net"'
set_key "$B" LoginREST.LocalAddress '"trinity.actual.battle.net"'
set_key "$B" Realm.CfgContentSetID '137'
set_key "$B" Realm.AlsoAcceptBuilds "\"$ACCEPT_BUILDS\""
set_key "$B" LoginDatabaseInfo "\"$DB_HOST;$DB_PORT;$DB_USER;$DB_PASSWORD;auth\""
}

# Only the file of the binary this container runs: both containers share the conf mount, and two
# concurrent rewrites of the same file would truncate it.
case "$(basename "${1:-worldserver}")" in
    bnetserver) configure_bnetserver ;;
    *)          configure_worldserver ;;
esac

exec "$@"
