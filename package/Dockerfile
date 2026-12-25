# What the Linux package is built in: Debian 13, so that the program runs on systems with glibc 2.38 or newer. The -dev
# packages are for SDL: it finds the system's window, sound and input libraries when it starts and needs none of them
FROM debian:trixie
RUN apt-get update && apt-get install -y --no-install-recommends ca-certificates curl git patch cmake ninja-build python3 pkgconf \
	g++ gcc-14-plugin-dev libgmp-dev libmpfr-dev libmpc-dev zlib1g-dev libvulkan-dev \
	libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxi-dev libxfixes-dev libxss-dev libxkbcommon-dev \
	libwayland-dev wayland-protocols libdecor-0-dev libdrm-dev libgbm-dev libegl-dev libudev-dev libdbus-1-dev \
	libasound2-dev libpulse-dev libpipewire-0.3-dev && rm -rf /var/lib/apt/lists/*
