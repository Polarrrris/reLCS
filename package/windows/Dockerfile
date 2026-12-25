# What the Windows package is built in: the cross compiler of Debian 13, with the files for its plugins
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates curl git patch cmake ninja-build python3 pkgconf zip \
	g++ g++-mingw-w64-x86-64-posix gcc-14-plugin-dev libgmp-dev libmpfr-dev libmpc-dev libz-mingw-w64-dev && rm -rf /var/lib/apt/lists/*
