# ForeverCore в Docker — соло-сервер WoW Forever (1.60.x) с ботами

> Английская версия этого гайда — в корневом [README.md](../README.md), раздел *Run the server in Docker*.
> Этот файл — полное русское руководство.

Готовый стек: MySQL 8.4 + `worldserver` + `bnetserver` в контейнерах, ядро — ветка
`forever-bots` этого форка (TrinityCore + модуль PlayerbotV2). Клиент остаётся на Windows.
Образ собирается в CI и публикуется в GHCR, так что локально компилировать ничего не нужно.

- образ: `ghcr.io/<owner>/forevercore:forever-bots` (+ неизменяемые теги `sha-<commit>`)
- сборка: `.github/workflows/docker-image.yml` — пуш в ветку `docker`, еженедельное
  подтягивание апстрима `Karrz1/ForeverCore:forever-bots`, ручной запуск с любым ref

## Что нужно

- Docker Desktop (Linux containers) или Docker Engine + compose v2, ~4 ГБ RAM сверху
  (база 2 ГБ + сервер + боты; 8 ГБ на всё спокойно), 10 ГБ диска
- клиент WoW Forever, билд из списка поддерживаемых апстримом (сейчас 1.60.1.71139)
- один раз права администратора на Windows: сертификат + строка hosts

## Быстрый старт

```powershell
git clone --depth 1 --branch forever-bots <this repository>
cd ForeverCore
cp .env.example .env          # заполнить пароли, DATA_DIR, CLIENT_DIR
```

1. **Сертификаты** (свой CA на `actual.battle.net`, кладётся в `docker/certs`):

```powershell
powershell -File docker/scripts/make-certs.ps1
powershell -File docker/trust-windows.ps1     # один раз, UAC: CA в хранилище + hosts
```

2. **Карты и navmesh** из своего клиента — один раз, 30–120 минут (боты без них не ходят):

```powershell
docker compose run --rm extract
```

`DATA_DIR` в `.env` — куда их положить (по умолчанию `./data`), `CLIENT_DIR` — папка клиента
(та, где лежит `.build.info`). Профиль `extract` — самая непроверенная часть стека (запускает апстримный
`tools/extract_client_data.sh` на смонтированном клиенте Windows); если не сработает, извлеките карты
Windows-репаком и укажите `DATA_DIR` на результат.

3. **Базы** — world/hotfixes из официального релиза, auth/characters/playerbot из схем апстрима:

```powershell
powershell -File docker/scripts/fetch-db.ps1
```

4. **Запуск** (первый старт импортирует базы, 20–40 минут):

```powershell
docker compose up -d
docker compose logs -f worldserver | Select-String "ready"
```

5. **Аккаунт** создаётся через консоль worldserver:

```powershell
docker attach wf-worldserver
# в консоли:
bnetaccount create you@local yourpassword
account set gmlevel you@local 3 -1      # если нужны GM-команды (.bot, .tele ...)
```

Отцепиться от консоли — `Ctrl+P`, `Ctrl+Q` (не `Ctrl+C`, иначе остановите сервер).

6. **Игра** — только через `WoWForeverLauncher.exe` из репака
   [Karrz1/Karrz-playerbots-wow-forever](https://github.com/Karrz1/Karrz-playerbots-wow-forever/releases):
   он подставляет в клиент ключ мира. Реалм `Trinity`, боты — `/fb` или `.summon all`.

## Как это устроено

```
docker-compose.yml      db + worldserver + bnetserver + профиль extract
Dockerfile              multi-stage сборка ядра (TOOLS=1, BUILD_PLAYERBOT_V2=1)
docker/entrypoint.sh    первый старт: копирует *.conf.dist в ./conf и подставляет db//data//logs//certs
docker/conf.d/          готовые оверрайды: реалм 70, Classic-правила, боты (large/medium/small)
docker/db/init/         SQL, который MySQL применяет на первом старте пустого тома
docker/certs/           свой CA + сертификат trinity.actual.battle.net
docker/scripts/         fetch-db, make-certs
```

- Конфиги живут на хосте в `./conf` — правьте их и делайте `docker compose restart worldserver`.
  `zz-9-local.conf` — ваш файл настроек (боты, рейты, соло-рейды), его не перезаписывает ничего.
- Персонажи и базы — в томе `wowforever_dbdata`; пересборка образа их не трогает.
- `Rate.*` по умолчанию 1 (как в оригинале). Соло-рейды, отсутствие аттюнментов и открытые
  врата AQ включаются в `conf/zz-1-wow-forever-realm.conf`.

## Обновление под фиксы апстрима

```powershell
gh workflow run docker-image.yml -f upstream_ref=forever-bots   # или кнопка Run workflow
```

Workflow сольёт `Karrz1/ForeverCore:forever-bots` в ветку `docker`, соберёт образ и запушит
`ghcr.io/<owner>/forevercore:forever-bots`. Дальше локально:

```powershell
docker compose pull
docker compose up -d
```

Локальная сборка из своего чекаута (без CI):

```powershell
docker compose build
# IMAGE=forevercore:local в .env
```

Схему базы обновляет сам worldserver при старте (обновления лежат в ядре и применяются из образа).

## Версия клиента

`docker/entrypoint.sh` прописывает `Realm.AlsoAcceptBuilds` (переменная `ACCEPT_BUILDS`, по умолчанию `71139`)
в `worldserver.conf` и `bnetserver.conf`, а также `Network.SkipBuildAuthKeyCheck = 1` — для 71139 auth-ключ
неизвестен. Сам реалм остаётся на билде из базы, новый клиент попадает на него через `AlsoAcceptBuilds`.
Появился новый билд — добавьте его: `ACCEPT_BUILDS=71139,71250 docker compose up -d`.

Конфиги читаются из `/opt/forever/etc/worldserver.conf.d` — ядро ищет каталог `<conf>.d` рядом со своим
скомпилированным конфигом, **а не** рядом с файлом из `-c`. В этом стеке это `docker/conf.d` (монтируется
только для чтения): свои оверрайды кладите туда, файлы читаются по алфавиту, побеждает последний.

## Частые проблемы

- **Лаунчер не находит игру** — он ищет `.build.info` только в Desktop/Downloads/Documents и корнях дисков
  и всего 25 секунд; клиент в `Program Files` часто не успевает найтись — укажите папку один раз вручную,
  она сохраняется в `%APPDATA%\forever-launcher\client.txt`.
- **Клиент логинится, но список реалмов пуст** — не запущен `worldserver`, либо в `auth.realmlist`
  `flag != 0`. Ещё реалм скрывается, если его `gamebuild` не совпадает с клиентом: добавьте билд в
  `Realm.AlsoAcceptBuilds` или выполните `UPDATE auth.realmlist SET gamebuild=<билд> WHERE id=70`.
- **`WOW51900319` при входе** — билд клиента не принят (см. выше) либо `Network.SkipBuildAuthKeyCheck`
  равен 0; смотрите `docker compose logs worldserver`. `docker compose logs worldserver | Select-String "ready"`.
- **WOW51900319 / server identity check failed** — не установлен CA (`trust-windows.ps1`) или
  игра запущена не через лаунчер.
- **`database structure is not up to date`** — импорт баз не доехал: `docker compose logs db`.
- **Порт занят** — 3307 (MySQL для отладки), 8085, 1119, 8081 уже кем-то используются.
- **Пересоздать базы с нуля** — `docker compose down -v` (персонажи пропадут).

## Лицензия

GPL-2.0, как и само ядро (см. `COPYING` в корне). Проект не связан с Blizzard Entertainment;
файлы игры не распространяются.
