#!/bin/bash
# package/build.sh [VERSION]: reLCS-VERSION-linux-x86_64.tar.gz, ready to play but for the player's disc. No game files.
# With docker; IN_CONTAINER=1: this is already a system like that of the Dockerfile (GitHub). JOBS: parallel jobs, default 4.
# PORTS: a checkout of https://github.com/Polarrrris/PortMaster-Ports (disc/ makes the game's files); fetched when not given
set -e
cd "$(dirname "$0")/.."
if [ -z "$IN_CONTAINER" ]; then
	docker build -q -t relcs-linux package
	exec docker run --rm -u "$(id -u):$(id -g)" -e IN_CONTAINER=1 -e JOBS="${JOBS:-4}" ${PORTS:+-e PORTS=/ports -v "$(realpath "$PORTS"):/ports:ro"} -v "$PWD:$PWD" -w "$PWD" relcs-linux package/build.sh "$1"
fi
SDL=2.32.10 SUM=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
B=build-linux; mkdir -p $B
if [ ! -e vendor/SDL2/CMakeLists.txt ]; then
	[ -f $B/SDL2.tar.gz ] || curl -fsSL -o $B/SDL2.tar.gz "https://github.com/libsdl-org/SDL/releases/download/release-$SDL/SDL2-$SDL.tar.gz"
	echo "$SUM  $B/SDL2.tar.gz" | sha256sum -c -
	rm -rf $B/sdl; mkdir $B/sdl; tar xzf $B/SDL2.tar.gz -C $B/sdl
	patch -s -d $B/sdl/SDL2-$SDL -p1 < vendor/SDL2-offscreen-vulkan.patch
	rm -rf vendor/SDL2; mv $B/sdl/SDL2-$SDL vendor/SDL2
fi
if [ -z "$PORTS" ]; then
	PORTS=$B/PortMaster-Ports
	[ -d $PORTS ] || git clone -q --depth 1 https://github.com/Polarrrris/PortMaster-Ports $PORTS
fi
cmake -G Ninja -S . -B $B -DCMAKE_TOOLCHAIN_FILE="$PWD/vendor/linux64.cmake" -DLCS_SYSTEM_SDL=OFF -DCMAKE_EXE_LINKER_FLAGS="-static-libstdc++ -static-libgcc"
cmake --build $B -j "${JOBS:-4}" --target reLCS

# only libraries that every system with a Vulkan driver has, and no newer glibc than 2.38
readelf -d $B/reLCS | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | while read -r l; do
	case $l in libc.so.6|libm.so.6|ld-linux-x86-64.so.2|libz.so.1|libvulkan.so.1) ;; *) echo "reLCS needs $l"; exit 1 ;; esac
done
newest=$(readelf -V $B/reLCS | grep -oE 'GLIBC_[0-9.]+' | sort -uV | tail -n 1)
[ "$(printf '%s\n' "$newest" GLIBC_2.38 | sort -V | tail -n 1)" = GLIBC_2.38 ] || { echo "reLCS needs $newest"; exit 1; }

name=reLCS${1:+-$1}-linux-x86_64; W=$(mktemp -d); O=$W/reLCS; mkdir -p $O/licenses
strip -o $O/reLCS $B/reLCS
CXX=g++ "$PORTS/disc/add.sh" $O
cp package/play.sh package/README.txt $O/
cp vendor/SDL2/LICENSE.txt $O/licenses/SDL2.txt; cp vendor/librw/LICENSE $O/licenses/librw.txt; cp vendor/glslang/LICENSE.txt $O/licenses/glslang.txt
chmod 755 $O/play.sh $O/reLCS
tar -C $W --owner=0 --group=0 -czf $name.tar.gz reLCS; rm -r $W; ls -l $name.tar.gz
