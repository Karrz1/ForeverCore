# Running ForeverCore with Docker

Runs this checkout as a server for the **WoW Forever client (Classic 1.60.1)**: MySQL, `worldserver` (with the
PlayerbotV2 bots), `bnetserver` (Battle.net login over TLS), the bots' optional language model bridge, and a one-shot extractor
for the game data. The image is compiled from the sources in this repository, so what runs is exactly what is checked
out. Everything Docker-specific lives in `docker/`.

It does the same as the manual setup in [doc/ForeverSetup.md](../doc/ForeverSetup.md) and
[doc/LinuxServerSetup.md](../doc/LinuxServerSetup.md): the same config keys as `contrib/linux/configure_server.sh`, the
same database release, the same login certificate.

## What you need

- Docker with Docker Compose v2 (Linux, or Docker Desktop / Colima on Windows and macOS).
- 8 GB of RAM to build (about 2 GB per compile job, see `BUILD_JOBS`), 4 GB or more to run, about 30 GB of disk for the
  build plus the game data.
- The WoW Forever client installed somewhere this machine can read, to extract the game data from.
- `openssl`, for the login certificate.

## 1. Settings

```sh
cd docker
cp .env.example .env
```

Edit `.env`: set the two passwords, and at least

| Setting | What |
|---|---|
| `PUBLIC_ADDRESS` | the address players reach the server at: `127.0.0.1` for this machine only, the LAN IP, or the public IP / DNS name |
| `REALM_LOCAL_ADDRESS`, `REALM_LOCAL_SUBNET_MASK` | the server's LAN IP and mask: players on that subnet are sent there instead |
| `WOW_DIR` | the `World of Warcraft` folder (the one holding `Data`, `.build.info` and `_forever_`) |
| `CLIENT_BUILD` | the client build(s) to accept, from the client's `.build.info` (`1.60.1.<build>`); see [doc/NewClientBuild.md](../doc/NewClientBuild.md) |
| `HOST_UID`, `HOST_GID` | owner of the extracted files in `./data` (`id -u`, `id -g`) |

Everything else has a working default; each line in `.env.example` says what it does.

## 2. Login certificate

The client logs in to `trinity.actual.battle.net` over TLS, so bnetserver needs a certificate for that name signed by
a root CA the players trust. Make your own:

```sh
./scripts/gen-certs.sh
```

It writes `certs/forever.cert.pem` and `certs/forever.key.pem` (used by bnetserver) and a root CA restricted to
`*.actual.battle.net` in `certs/ca/`. Give players `certs/ca/forever_root_ca.crt` only; **never share
`certs/ca/forever_root_ca.key`**. The server certificate is valid for 395 days (Apple's TLS rejects longer ones); run the
script again before it runs out, and it reuses the CA.

## 3. Build

```sh
docker compose build
```

This compiles worldserver, bnetserver and the map extractors and downloads the Forever database release. It takes a
while (well over an hour with 4 jobs on a small machine). The same image can be built without Compose, from the
repository root: `docker build -f docker/Dockerfile -t forevercore .`

## 4. Game data

```sh
docker compose run --rm extractor
```

Extracts `dbc`, `gt`, `cameras`, `maps` and `vmaps` from `WOW_DIR` (mounted read-only) into `./data`, then generates the
`mmaps` navigation mesh. The mesh takes the longest; world bots are only placed where it exists, and pathfinding
(`MMAP_PATHFINDING=1`) uses it. `EXTRACT_MMAPS=0` skips it, and `docker compose run --rm -e MMAPS_ONLY=1 extractor`
generates it later from the data already in `./data` (no client needed).

The client is CASC product `wowf` since build 70790; for an older `_classic_beta_` install set
`CASC_PRODUCT=wow_classic_beta`.

## 5. Start

```sh
docker compose up -d
docker compose logs -f worldserver
```

On the first start MySQL creates the databases and the `DB_USER` account (`mysql-init/`), and worldserver imports the
database release and applies every `sql/custom` update after it, plus the bots' shared `playerbot` database. That takes
a few minutes. bnetserver waits for realm 70 to exist, then writes `PUBLIC_ADDRESS`, `REALM_LOCAL_ADDRESS` and
`REALM_NAME` into `auth.realmlist`.

Later starts only apply new updates, so updating is: pull, `docker compose build`, `docker compose up -d`.

Create an account in the worldserver console:

```sh
docker compose attach worldserver   # leave with Ctrl+P, Ctrl+Q (Ctrl+C stops the server)
bnetaccount create mail@example.com Password
account set gmlevel 1#1 3 -1        # optional: GM for that game account, needed to command bots
```

## 6. Connect the client

On every player's PC (and see the checklist in [doc/ForeverSetup.md](../doc/ForeverSetup.md#hosting-for-other-players)):

1. Trust `forever_root_ca.crt` as a root CA (Windows: import it into "Trusted Root Certification Authorities").
2. Add a hosts entry `<PUBLIC_ADDRESS> trinity.actual.battle.net` (`127.0.0.1` when the client runs on the server
   machine).
3. Start the client with the
   [Forever launcher](https://github.com/Karrz1/Karrz-playerbots-wow-forever/releases/latest/download/WoWForeverLauncher.exe):
   pick join and enter the server's address.

The server's own copy of that hosts entry is in `docker-compose.yml` (`extra_hosts`), because bnetserver must resolve
the login name itself before it starts.

### Ports

Open these TCP ports to the players (no UDP):

| Port | Service | What for |
|---|---|---|
| 1119 | bnetserver | Battle.net login (TLS) |
| 8081 | bnetserver | login REST API (launcher login, game login ticket) |
| 8085 | worldserver | the game, once in the realm |

MySQL (3306) and SOAP (7878) are never published: they are only on the internal Docker network.

## Bots

The image always builds the PlayerbotV2 bots into worldserver. Their defaults come from the module's
`zz-forever-bots.conf`; every key is documented in `src/modules/PlayerbotV2/conf/playerbot.conf.dist`. Count about
3 GB of RAM plus 4 MB per awake bot, and lower `Playerbot.World.MaxBots` (see below) on a small machine.

- **Shared database**: `mysql-init` creates `playerbot`, and worldserver imports its schema and data on the first start.
  On a MySQL volume created before the bots, create it once as root:
  `CREATE DATABASE playerbot; GRANT ALL ON playerbot.* TO 'trinity'@'%';`
- **Add-ons**: players need the bots' add-ons in `_forever_/Interface/AddOns`. The image carries the ones matching this
  server in `/opt/trinitycore/addons`: `docker compose cp worldserver:/opt/trinitycore/addons ./addons`.
- **Bot chat** (off by default, like `Playerbot.Bridge.Enable`): the `bot-bridge` service runs
  `src/modules/PlayerbotV2/tools/bot_bridge_ollama.py` (see `src/modules/PlayerbotV2/BOT_BRIDGE.md`). It shares a folder
  with worldserver and asks a model on an OpenAI-style service, `BOT_BRIDGE_URL` with model `BOT_BRIDGE_MODEL`. The
  default is Ollama on the Docker host (`ollama pull llama3.2:3b`; Ollama must listen on an address the containers
  reach, e.g. `OLLAMA_HOST=0.0.0.0`). Without a reachable model the bots use their fixed lines. `BOT_SWEARING=1` lets
  them swear (rude words only). To turn it on, set `BOT_BRIDGE=1` and `COMPOSE_PROFILES=bot-chat` in `.env` (the
  profile starts the `bot-bridge` service), then `docker compose build bot-bridge` and `docker compose up -d`.

## Configuration

The entrypoint writes `worldserver.conf` and `bnetserver.conf` from the `.dist` files on every start, from `.env`. To
change anything else, put `Key = Value` lines in `overrides/worldserver.conf` or `overrides/bnetserver.conf` (start from
the `.example` files) and restart the service. Overrides win over everything, including the bots' own config files:

```
Rate.XP.Kill = 2
Playerbot.World.MaxBots = 100
```

## Files

| Path | What it is |
|---|---|
| `Dockerfile` | Compiles the servers and the extractors from the repository root, downloads the database release; `bot-bridge` target for the bot chat bridge. |
| `Dockerfile.dockerignore` | Keeps `.git`, build folders and the local parts of `docker/` out of the build context. |
| `docker-compose.yml`, `.env.example` | mysql, worldserver, bnetserver, bot-bridge (profile `bot-chat`), extractor (profile `tools`). |
| `entrypoint.sh` | Writes the configs from the environment at start, sets the realm address. |
| `extract.sh` | Game data extraction (maps, vmaps and the mmaps navigation mesh). |
| `mysql-init/` | Creates the databases and the server's MySQL user on the first MySQL start. |
| `overrides/` | Your config overrides (`*.example` to start from). |
| `scripts/gen-certs.sh` | Your own root CA and the login certificate. |

`.env`, `data/`, `certs/` and `overrides/*.conf` are git-ignored; keep it that way, they hold passwords and keys.

The Dockerfile patches CascLib (`dep/CascLib`) in the build so the extractor can read a client mounted read-only.

## Related

- [ForeverCoreLauncher](https://github.com/blairham/ForeverCoreLauncher): a launcher and an account sign-up website that
  run next to this server (the website joins the `forever` network).
- [ForeverDeploy](https://github.com/blairham/ForeverDeploy): an example deployment of this image on Kubernetes (AWS EKS).

Not affiliated with or endorsed by Blizzard Entertainment. You need your own access to the game.
