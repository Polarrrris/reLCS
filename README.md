# reLCS

GTA: Liberty City Stories, decompiled from the PlayStation 2 version to C++, running natively on Linux (x86-64 and ARM64) and Windows with a Vulkan renderer.

This is a decompilation of the original executable, not a modification of reVC or of the earlier reLCS projects. The code was written from the machine code of the American version (SLUS-21423) and compared with it: **all 4,993 functions of the game compile to the same instructions as the original** (605,000 instructions). Put together at their places, the compiled pieces are also byte for byte what stands in the original executable: 91.7 % of it comes from this source. The rest isn't included: mostly Sony's libraries and the C library, and what is left of functions that the original linker removed. GitHub checks it after every change with checksums ([matching](https://github.com/Polarrrris/reLCS/actions/workflows/matching.yml)), and you can check it with your own copy of the game: [tools/README.md](tools/README.md) says how, and what had to be changed in the compiler, because the exact build used for the game isn't known. In some places more than one way to write the code gives the same instructions, so the form here need not be the one of the original source. The executable has no list of names. Most names of functions come from the Android version of the same game, which still has them; others come from reVC and public libraries, and about one in eight is ours. [tools/names.csv](tools/names.csv) says which is which. Names of variables follow reVC where the game has the same thing.

- **Vulkan** through [librw](https://github.com/aap/librw), with the Vulkan backend of [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **The game at its original 30 Hz, the picture at the rate of the screen**: camera, people, vehicles and moving parts are interpolated
- **Wide screen**, or the original 4:3
- **A menu page for the picture** ("PS2 Graphics"): glow, colour filter, frame rate, resolution, screen shape, shaders
- Two ways of drawing: one that follows the PS2's graphics chip closely, and a short one for handhelds
- Sound, radio and saving as in the PS2 version
- The files of the PS2 disc are used as they are, without converting them

No game files, executables or saves are included. You need your own disc of the American PS2 version.

**Looking for the R36S / PortMaster package?** See [reLCS-PortMaster](https://github.com/Polarrrris/reLCS-PortMaster).

**The previous reLCS**, which was built on the source of reVC, is now [reLCS-Legacy](https://github.com/Polarrrris/reLCS-Legacy). Its converted game files and its saves don't work here.

## State

- Automatic tests start the missions, side jobs and other activities of the game with a player that goes to the targets by itself. They look for crashes and wrong memory accesses. Not every mission was played to its end, neither by the tests nor by hand.
- Played on the Steam Deck and the R36S.
- The Windows version is new and was only tested in Wine so far. [Reports](https://github.com/Polarrrris/reLCS/issues) from real Windows PCs are welcome.
- The movies at the start aren't played.
- Only SLUS-21423 was tested. Other versions will not work: the tables of the game fit this one.

## Download and play

You need a 64-bit PC with a Vulkan driver, and Windows 10 or 11, the Steam Deck, or Linux with glibc 2.38 or newer (Ubuntu 24.04, Debian 13, SteamOS 3.7, or newer ones).

1. Download `reLCS-…-windows-x86_64.zip` or `reLCS-…-linux-x86_64.tar.gz` from the [releases](https://github.com/Polarrrris/reLCS/releases) and unpack it.
2. Copy the image of your disc into the folder, as an `.iso` or `.chd`. Any name will do.
3. Start `play.exe` or `play.sh`. The first start makes the game's files from the image and needs 1.9 GB; then you can delete the image.

On the Steam Deck, unpack it in Desktop Mode, add `play.sh` with "Add a Non-Steam Game", and start it in Game Mode. Windows may warn about a program it doesn't know (it isn't signed): "More info", "Run anyway". GitHub builds the packages after every change ([`package/`](package)); the builds between releases are under [Actions](https://github.com/Polarrrris/reLCS/actions/workflows/build.yml).

**Something is wrong, or it works well?** [Tell me](https://github.com/Polarrrris/reLCS/issues/new?template=problem.yml), one sentence is enough. When the game stops with an error, it offers to open a report that is already filled in. `log.txt` in the game's folder says the version, the graphics card and, after a crash, where in the program it happened.

## Build on Linux

You need Bash, Git, CMake, Ninja, GCC with its plugin headers (`gcc-14-plugin-dev` on Debian, included on Arch), and development files for SDL2 and zlib. Clang doesn't work, because the build uses a GCC plugin to group floating point products like the original compiler. Running the game needs a Vulkan driver.

```bash
git clone https://github.com/Polarrrris/reLCS.git
cd reLCS
./build.sh
```

This gives `build/reLCS`. `JOBS` sets the number of parallel jobs (default 4). `ARM64=1 ./build.sh` builds `build-arm64/reLCS` for handhelds with a cross compiler in a Docker container. `package/windows/build.sh` builds the Windows package on Linux, also in a container.

## Play your own build

Copy all files of your disc into a folder (the one with `SYSTEM.CNF` and `SLUS_214.23`). The files are only read. Then:

```bash
mkdir -p ~/reLCS/saves
LCS_DATA=~/reLCS/disc LCS_SAVE=~/reLCS/saves RW_VK_CACHE_DIR=~/reLCS/cache build/reLCS
```

Controllers work through SDL2; keyboard and mouse are laid out as in the PC version of Vice City. Alt + Enter switches to full screen.

The menu has two pages for the picture, both in Display. "Graphics": the shape of the screen, the resolution, the frame rate, the scaling and the shaders. "PS2 Graphics": what the picture of the PS2 has. The same and more is in `settings.txt` beside the saves (1 = on, 0 = off unless it says something else). A variable has priority over the file:

| Entry | Variable | |
|---|---|---|
| `widescreen` | `LCS_WIDE` | the picture fills the window; off: 4:3 |
| `framerate` | `LCS_FRAMERATE` | 30, 40, 60, 90 or 120; 0: that of the screen. The game itself always runs at 30 |
| `fullscreen` | `LCS_FULLSCREEN` | |
| `simpleshaders` | `LCS_SIMPLE` | the short way of drawing, for handhelds; from the next start. What was chosen in the menu has priority over the variable |
| `ps2graphics` | `LCS_PS2GRAPHICS` | what the PS2 does to the whole picture; off: none of the next five, and no trails |
| `ps2resolution` | `LCS_PS2RESOLUTION` | drawn with 640 x 448 pixels |
| `glow` | `LCS_GLOW` | bright parts shine |
| `colourfilter` | `LCS_COLOURFILTER` | softer, in the colour of the hour |
| `tvsoftening` | `LCS_TVSOFTENING` | neighbouring lines are blended |
| `colours16bit` | `LCS_COLOURS16BIT` | 16 bit colours, dithered |
| `scale` | `LCS_SCALE` | the size at which the picture is drawn: 0: half, 1: three quarters, 2: all pixels that are shown |
| `sharpscaling` | `LCS_SHARPSCALING` | pixels with hard edges |

## Folders

`src/` has the folders of reVC (`core`, `control`, `peds`, `vehicles`, `renderer` ...). In addition:

| | |
|---|---|
| `src/leeds`, `src/rsl` | base and render library of the original |
| `src/fakersl`, `src/rw` | stand in for that render library, on librw |
| `src/rsl/vu`, `src/math/VuCollision.dsm` | programs of the vector units in assembly language, as in the original, only for the comparison |
| `src/zlib` | zlib 1.2.2 as in the original, only for the comparison |
| `src/skel` | window, input, sound, files and memory card for the PC |
| `src/extras` | settings of the PC version |
| `pc/` | small helpers for the build: floating point as on the PS2 |
| `vendor/` | librw and glslang |

`package/` builds the downloads. `cmake/game_files.txt` lists the decompiled files; the others were written for this port. Addresses in comments are those of the original executable.

The functions give the same instructions as the original, but the same instructions can come from different source. Where the source is in doubt, a mark says how much:

| Mark | Meaning |
|---|---|
| `//! FAKE:` | not natural, only there to get the same instructions; the original surely or probably looked different |
| `//! GUESS:` | something certainly stood here, but what it was is guessed |
| `//! MAYBE:` | plausible, but not proved, for example a small helper function of ours |
| `//! @bug` | a mistake of the original game, kept as it is ("probably" where that is not certain) |

"name ours" in a comment means that only the name is not known.

The form of the source is set in `.clang-format`; `./format.sh` applies it, and GitHub checks it after every change.

## Origin and credits

- Rockstar Leeds and Rockstar North made the game.
- [re3/reVC](https://github.com/halpz/re3) by aap, erorcun, Fire_Head, Nick007J, Serge, shfil and other contributors: names, class members and the structure of the source.
- [librw](https://github.com/aap/librw) by aap and contributors ([license](vendor/librw/LICENSE)), [glslang](https://github.com/KhronosGroup/glslang) ([license](vendor/glslang/LICENSE.txt)), [SDL2](https://www.libsdl.org).
- [Sanny Builder Library](https://library.sannybuilder.com): names of script commands.
- `src/zlib`: [zlib](https://zlib.net) 1.2.2, Copyright (C) 1995-2004 Jean-loup Gailly and Mark Adler (license in [zlib.h](src/zlib/zlib.h)), with a change for this game, see the README there.
- `src/libm`: mathematics of fdlibm, Copyright (C) 1993 by Sun Microsystems, Inc.

Like re3 and reVC, this code has no license:

> We don't feel like we're in a position to give this code a license.\
> The code should only be used for educational, documentation and modding purposes.\
> We do not encourage piracy or commercial use.\
> Please keep derivate work open source and give proper credit.

This project is unofficial, isn't connected to Rockstar Games or Take-Two, and gives no rights to the original game.
