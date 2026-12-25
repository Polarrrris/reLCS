# Cross compiler for the 64-bit ARM program (R36S: Debian 13, glibc 2.41). The game needs g++ with plugins (pc/foldplugin.cpp). bash cmake/build-arm64.sh makes the image
FROM debian:trixie
RUN dpkg --add-architecture arm64 && apt-get update && apt-get install -y --no-install-recommends cmake ninja-build python3 make g++ g++-aarch64-linux-gnu gcc-14-plugin-dev-aarch64-linux-gnu libgmp-dev libmpfr-dev libmpc-dev libsdl2-dev:arm64 zlib1g-dev:arm64 && rm -rf /var/lib/apt/lists/*
