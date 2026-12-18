# syntax=docker/dockerfile:1.7

FROM ubuntu:26.04 AS build
ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        ca-certificates cmake ninja-build g++ git \
        libboost-dev libboost-filesystem-dev libboost-locale-dev libboost-program-options-dev \
        libboost-regex-dev libboost-thread-dev libssl-dev libreadline-dev zlib1g-dev libbz2-dev \
        libmysqlclient-dev \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY . .
ARG BUILD_JOBS=
RUN if git -C /src rev-parse --verify -q HEAD >/dev/null 2>&1; then git_option=-DWITHOUT_GIT=0; else git_option=-DWITHOUT_GIT=1; fi \
    && cmake -G Ninja -S /src -B /build "$git_option" \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/opt/trinitycore -DCONF_DIR=/opt/trinitycore/etc \
        -DSERVERS=1 -DSCRIPTS=static -DTOOLS=1 -DWITH_WARNINGS=0 -DWITH_COREDEBUG=0 -DBUILD_TESTING=0 \
        -DEMBED_BUILD_PATHS=0 \
    && cmake --build /build ${BUILD_JOBS:+-j "$BUILD_JOBS"} \
    && cmake --install /build \
    && rm -rf /build \
    && mkdir -p /opt/trinitycore/sql \
    && cp -a /src/sql/base /src/sql/create /src/sql/custom /src/sql/updates /opt/trinitycore/sql/ \
    && /opt/trinitycore/bin/worldserver --version \
    && /opt/trinitycore/bin/bnetserver --version

RUN find /opt/trinitycore -type f -perm -u+x -exec ldd {} + 2>/dev/null \
        | awk '/=> \//{print $3}' | sort -u \
        | while read -r lib; do dpkg -S "$(realpath "$lib")" 2>/dev/null || dpkg -S "$lib"; done \
        | cut -d: -f1 | sort -u > /opt/runtime-packages \
    && cat /opt/runtime-packages

ARG DIST_NAME=forevercore-linux-x64
RUN mkdir -p /out \
    && tar -C /opt -czf "/out/$DIST_NAME.tar.gz" trinitycore \
    && cd /out && sha256sum "$DIST_NAME.tar.gz" > "$DIST_NAME.tar.gz.sha256"

FROM scratch AS dist
COPY --from=build /out/ /

FROM ubuntu:26.04 AS runtime
ARG DEBIAN_FRONTEND=noninteractive
COPY --from=build /opt/runtime-packages /tmp/runtime-packages
RUN apt-get update \
    && apt-get install -y --no-install-recommends ca-certificates mysql-client tzdata $(grep -v -E '^(libc6|libgcc-s1|libstdc\+\+6)$' /tmp/runtime-packages) \
    && rm -rf /var/lib/apt/lists/* /tmp/runtime-packages \
    && groupadd --system --gid 10001 trinity \
    && useradd --system --uid 10001 --gid trinity --home-dir /opt/trinitycore --no-create-home trinity
COPY --from=build /opt/trinitycore /opt/trinitycore
COPY contrib/Docker/Forever/entrypoint.sh /usr/local/bin/forevercore-entrypoint
RUN mv /opt/trinitycore/etc /opt/trinitycore/etc.dist \
    && mkdir -p /opt/trinitycore/etc /opt/trinitycore/data /opt/trinitycore/logs /opt/trinitycore/tdb \
    && chown trinity:trinity /opt/trinitycore/etc /opt/trinitycore/data /opt/trinitycore/logs /opt/trinitycore/tdb
ARG VERSION=dev
ARG REVISION=unknown
LABEL org.opencontainers.image.source="https://github.com/atho-athome/TrinityCore" \
      org.opencontainers.image.title="ForeverCore" \
      org.opencontainers.image.version="${VERSION}" \
      org.opencontainers.image.revision="${REVISION}"
ENV PATH=/opt/trinitycore/bin:$PATH \
    TC_SOURCE_DIRECTORY=/opt/trinitycore \
    TC_DATA_DIR=/opt/trinitycore/data \
    TC_LOGS_DIR=/opt/trinitycore/logs
USER trinity
WORKDIR /opt/trinitycore/tdb
VOLUME ["/opt/trinitycore/etc", "/opt/trinitycore/data", "/opt/trinitycore/logs"]
EXPOSE 1119 8081 8085 8086
ENTRYPOINT ["/usr/local/bin/forevercore-entrypoint"]
CMD ["worldserver"]
