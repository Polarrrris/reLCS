#!/bin/bash
# package/windows/build.sh [VERSION]: reLCS-VERSION-windows-x86_64.zip, ready to play but for the player's disc. No game files.
# With docker; IN_CONTAINER=1: this is already a system like that of the Dockerfile (GitHub). JOBS: parallel jobs, default 4.
# PORTS: a checkout of https://github.com/Polarrrris/PortMaster-Ports (disc/ makes the game's files); fetched when not given
set -e
cd "$(dirname "$0")/../.."
if [ -z "$IN_CONTAINER" ]; then
	docker build -q -t relcs-windows package/windows
	exec docker run --rm -u "$(id -u):$(id -g)" -e IN_CONTAINER=1 -e JOBS="${JOBS:-4}" ${PORTS:+-e PORTS=/ports -v "$(realpath "$PORTS"):/ports:ro"} -v "$PWD:$PWD" -w "$PWD" relcs-windows package/windows/build.sh "$1"
fi
B=build-windows; mkdir -p $B
. package/sdl.sh
T=x86_64-w64-mingw32
cmake -G Ninja -S . -B $B -DCMAKE_TOOLCHAIN_FILE="$PWD/vendor/windows64.cmake" -DSDL_OFFSCREEN=ON
cmake --build $B -j "${JOBS:-4}" --target reLCS

name=reLCS${1:+-$1}-windows-x86_64; W=$(mktemp -d); O=$W/reLCS; mkdir -p $O/licenses
$T-strip --strip-debug -o $O/reLCS.exe $B/reLCS.exe	# the names of the functions stay, for reports (src/skel/CrashReport.cpp)
echo "reLCS ${1:-build $(git log -1 --format='%h of %cs')}" > $O/version.txt	# for reports: package/play.sh, play.cpp
$T-windres package/windows/app.rc $B/app.o
CXX=$T-g++-posix EXTRA=$PWD/$B/app.o "$PORTS/disc/add.sh" $O
$T-g++-posix -std=c++17 -O2 -s -static -municode -mwindows -o $O/play.exe package/windows/play.cpp $B/app.o -lcomdlg32 -lole32 -lshell32 -luuid
# only libraries of Windows itself, and the one of the graphics driver
for f in $O/*.exe; do
	$T-objdump -p $f | sed -n 's/.*DLL Name: //p' | while read -r l; do
		case ${l,,} in kernel32.dll|user32.dll|gdi32.dll|winmm.dll|imm32.dll|ole32.dll|oleaut32.dll|version.dll|advapi32.dll|setupapi.dll|shell32.dll|comdlg32.dll|msvcrt.dll|vulkan-1.dll) ;; *) echo "$f needs $l"; exit 1 ;; esac
	done
done
sed 's/$/\r/' package/windows/README.txt > $O/README.txt
cp vendor/SDL2/LICENSE.txt $O/licenses/SDL2.txt; cp vendor/librw/LICENSE $O/licenses/librw.txt; cp vendor/glslang/LICENSE.txt $O/licenses/glslang.txt
rm -f $name.zip; (cd $W && zip -qr9 -X "$OLDPWD/$name.zip" reLCS); rm -r $W; ls -l $name.zip
