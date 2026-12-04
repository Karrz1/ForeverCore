# syntax=docker/dockerfile:1
#
# ForeverCore in a Linux container: WoW Forever (1.60.x) server, TrinityCore `forever-bots`
# branch with the PlayerbotV2 bot module.
#
#   docker build -t forevercore:forever-bots .
#
# The image carries worldserver, bnetserver, the map extractors (TOOLS=1) and the upstream
# tools/extract_client_data.sh helper. Game data and configs are mounted, never baked in.

FROM ubuntu:24.04 AS build
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        git cmake make gcc g++ pkg-config ca-certificates \
        libmysqlclient-dev libssl-dev libbz2-dev libreadline-dev libncurses-dev libboost-all-dev \
    && rm -rf /var/lib/apt/lists/*

# The commit the image was built from (shown by rebuild.ps1 / written into /opt/forever/COMMIT.txt).
ARG GIT_COMMIT=unknown

COPY . /src
RUN rm -rf /src/.git

# BUILD_PLAYERBOT_V2=1 pulls in the bot module; TOOLS=1 builds mapextractor/vmap*/mmaps_generator.
RUN cmake -S /src -B /build \
        -DCMAKE_INSTALL_PREFIX=/opt/forever \
        -DCMAKE_BUILD_TYPE=Release \
        -DSERVERS=1 -DSCRIPTS=static -DTOOLS=1 \
        -DWITH_WARNINGS=0 \
        -DBUILD_PLAYERBOT_V2=1 \
 && cmake --build /build -j"$(nproc)" \
 && cmake --install /build \
 && printf '%s\n' "${GIT_COMMIT}" > /opt/forever/COMMIT.txt \
 && install -m 0755 /src/tools/extract_client_data.sh /opt/forever/bin/extract_client_data.sh

FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        libmysqlclient-dev libssl-dev libbz2-dev libreadline-dev libncurses-dev libboost-all-dev \
        mysql-client ca-certificates tzdata bash \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /opt/forever /opt/forever
# worldserver applies database updates with the mysql CLI, reading the SQL from the build's source tree
COPY --from=build /src/sql /src/sql
COPY docker/conf.d /opt/forever/conf.d-seed
COPY docker/entrypoint.sh /usr/local/bin/forever-entrypoint.sh
RUN chmod +x /usr/local/bin/forever-entrypoint.sh

WORKDIR /opt/forever/bin
ENV PATH=/opt/forever/bin:$PATH
VOLUME ["/data", "/logs"]

ENTRYPOINT ["/usr/local/bin/forever-entrypoint.sh"]
CMD ["worldserver", "-c", "/etc/forever/worldserver.conf"]
