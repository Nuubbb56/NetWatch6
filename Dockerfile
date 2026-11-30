# syntax=docker/dockerfile:1

FROM debian:bookworm-slim AS build

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        build-essential \
        ca-certificates \
        cmake \
        libsqlite3-dev \
        ninja-build \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY . .

RUN cmake -S . -B /build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DNETWATCH6_BUILD_TESTS=OFF \
    && cmake --build /build --target netwatch6 --parallel \
    && cmake --install /build --prefix /opt/netwatch6 \
    && test -x /opt/netwatch6/bin/netwatch6

FROM debian:bookworm-slim AS runtime

RUN apt-get update \
    && DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends \
        ca-certificates \
        libgcc-s1 \
        libsqlite3-0 \
        libstdc++6 \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /opt/netwatch6/ /opt/netwatch6/

RUN mkdir -p \
        /opt/netwatch6/share/netwatch6/dashboard \
        /opt/netwatch6/share/netwatch6/data \
        /opt/netwatch6/share/netwatch6/logs \
    && chown -R 65532:65532 \
        /opt/netwatch6/share/netwatch6/dashboard \
        /opt/netwatch6/share/netwatch6/data \
        /opt/netwatch6/share/netwatch6/logs \
    && chmod -R a-w /opt/netwatch6/bin /opt/netwatch6/share/netwatch6/config

WORKDIR /opt/netwatch6/share/netwatch6

# Der Standardlauf ist absichtlich unprivilegiert und arbeitet mit Simulationsdaten.
USER 65532:65532

ENTRYPOINT ["/opt/netwatch6/bin/netwatch6"]
CMD ["--simulate", "--once"]
