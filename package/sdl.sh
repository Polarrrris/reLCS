# package/sdl.sh, for the build.sh of both packages: vendor/SDL2, the release with SDL2-offscreen-vulkan.patch. B: the build folder
SDL=2.32.10 SUM=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165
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
