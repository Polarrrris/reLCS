# reLCS

GTA: Liberty City Stories, decompiled from the PlayStation 2 version to C++, running natively on Linux (x86-64 and ARM64) and Windows with a Vulkan renderer.

This is a decompilation of the original executable, not a modification of reVC or of the earlier reLCS projects. The code was written from the machine code of the American version (SLUS-21423) and compared with it: **all 4,993 functions of the game compile to the same instructions as the original** (605,000 instructions). Put together at their places, the compiled pieces are also byte for byte what stands in the original executable: 91.7 % of it comes from this source. The rest isn't included: mostly Sony's libraries and the C library, and what is left of functions that the original linker removed. GitHub checks it after every change with checksums ([matching](https://github.com/Polarrrris/reLCS/actions/workflows/matching.yml)), and you can check it with your own copy of the game: [tools/README.md](tools/README.md) says how, and what had to be changed in the compiler, because the exact build used for the game isn't known. In some places more than one way to write the code gives the same instructions, so the form here need not be the one of the original source. The executable has no list of names. Most names of functions come from the Android version of the same game, which still has them; others come from reVC and public libraries, and about one in eight is ours. [tools/names.csv](tools/names.csv) says which is which. Names of variables follow reVC where the game has the same thing.

- **Vulkan** through [librw](https://github.com/aap/librw), with the Vulkan backend of [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **The game at its original 30 Hz, the picture at the rate of the screen**: camera, people, vehicles, moving parts, effects and the radar are interpolated
- **Wide screen**, or the original 4:3
- **Mouse and keyboard as in a PC game**: the mouse looks around and aims directly, the player can walk while he aims and fires, all keys can be changed, and the menu and the map work with the mouse
- **Houses and cars keep their full models at every distance**, and the draw distance, the number of people and the number of cars can be set
- **Try again after a failed mission**, without driving back to where it began
- **Menu pages for the picture**: screen shape, frame rate, anti-aliasing, and each effect of the PS2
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

Controllers work through SDL2. Alt + Enter switches to full screen.

Keyboard and mouse are laid out as in the PC version of Vice City. The mouse turns the view and aims by itself, not as a copy of the right stick, and it works in the menu. The texts of the game show pictures of your keys and not the buttons of the PS2 as soon as you use the keyboard; with a controller they show the buttons. Left Alt walks slowly. OPTIONS, KEYBOARD AND MOUSE in the pause menu has the sensitivity, the direction, the way of aiming and all keys, up to three for each action: Enter changes one, Backspace clears it, and the menu says which action has lost a key. They are kept in `keys.txt` beside the saves, which can be edited too.

The pause menu is laid out and used like that of the PC versions of III and Vice City: a list with the names on the left and the values on the right. The arrow keys or the mouse choose, Enter or a click opens a page or goes to the next value, the wheel or left and right change a value, sliders can be pulled, and Escape or the right mouse button goes one page back at once. On the map the left button moves it, the wheel or Page Up and Page Down enlarge it, the right button or Enter sets the marker, and L shows the legend. With a controller A chooses and B goes back; on the map A sets the marker, X shows the legend and the shoulder buttons enlarge it. MENU STYLE in DISPLAY brings back the menu of the PS2 with its bar of pages and its buttons, where triangle goes back.

When a mission has failed, the game asks whether you want to try again. As in reVC, it is saved by itself when the mission begins, and this save is loaded: place, weapons, armour, money and clock are as they were. It is a file of its own, `mission.retry`, and never replaces one of your saves. The first mission and those that begin in a vehicle (taxi, ambulance ...) do not have this. MISSION RETRY in Display turns it off.

The cheats of the PC version of Vice City can be typed while playing, and a few that only this game has:

| | |
|---|---|
| `THUGSTOOLS` `PROFESSIONALTOOLS` `NUTTERTOOLS` | weapons |
| `PRECIOUSPROTECTION` `ASPIRINE` `IFIWEREARICHMAN` | armour, health, money |
| `YOUWONTTAKEMEALIVE` `LEAVEMEALONE` `CHASESTAT` | the police: more, none, show how the chase goes |
| `APLEASANTDAY` `ALOVELYDAY` `ABITDRIEG` `CATSANDDOGS` `CANTSEEATHING` | weather |
| `LIFEISPASSINGMEBY` `ONSPEED` `BOOOOOORING` | faster clock, faster and slower game |
| `PANZER` `RUBBISHCAR` | a Rhino, a Trashmaster |
| `BIGBANG` `GREENLIGHT` `MIAMITRAFFIC` `IWANTITPAINTEDBLACK` `AHAIRDRESSERSCAR` `GRIPISEVERYTHING` `SEAWAYS` `GLASSCARS` `BIKEWHEELS` | cars |
| `FIGHTFIGHTFIGHT` `NOBODYLIKESME` `OURGODGIVENRIGHTTOBEARARMS` `HOPINGIRL` `FANNYMAGNET` `STILLLIKEDRESSINGUP` `BIGHEADS` `ICANTTAKEITANYMORE` | people |
| `UPSIDEDOWN` `SHOWCREDITS` | the picture upside down, the credits |

The pause menu has two pages for the picture, both in OPTIONS (in the menu of the PS2: in Display). GRAPHICS: window or full screen, the aspect ratio, the resolutions of this aspect ratio (in a window: its size; on the full screen: up to that of the screen), the render scale (the picture is drawn larger or smaller than it is shown), anti-aliasing, the frame rate, vsync, the scaling, how far and how fully the city is drawn, and how many people and cars there are. PS2 GRAPHICS: what the picture of the PS2 has. Changes work at once and are kept in `settings.txt` beside the saves (1 = on, 0 = off unless it says something else). A variable has priority over the file:

| Entry | Variable | |
|---|---|---|
| `widescreen` | `LCS_WIDE` | the picture fills the window; off: 4:3 |
| `shape` | `LCS_SHAPE` | the aspect ratio: 0: that of the screen or the window, 1: 4:3, 2: 5:4, 3: 16:10, 4: 16:9, 5: 21:9. What is left of the window stays black |
| `framerate` | `LCS_FRAMERATE` | pictures a second: 30 (as on the PS2) up to 240, 0: as many as the screen shows, -1: without a limit. The game itself always runs at 30 steps a second, what is between them is worked out |
| `vsync` | `LCS_VSYNC` | on: the picture waits for the screen. Off: it does not, and it can tear |
| `fullscreen` | `LCS_FULLSCREEN` | |
| `screenwidth` `screenheight` | `LCS_SCREENWIDTH` `LCS_SCREENHEIGHT` | full screen: the resolution; 0: that of the screen |
| `windowwidth` `windowheight` | `LCS_WINDOWWIDTH` `LCS_WINDOWHEIGHT` | the size of the window; it is also kept when you pull the window |
| `picturescale` | `LCS_SCALE` | render scale: the size at which the picture is drawn, in percent of the resolution, 33 to 200. More than 100 is smoother and slower. `scale` of older versions is taken over |
| `smoothedges` | `LCS_ANTIALIASING` | anti-aliasing: smooth edges; without it distant poles, cables and fences flicker. 0: off (the default on handhelds with ARM processors), 1: 4 samples for each pixel, 2: 8 samples, 3: as many as the graphics card can do at this size. `antialiasing` of older versions is taken over |
| `wholecity` | `LCS_WHOLECITY` | on: houses and cars keep their full models at every distance, and nothing changes while one drives past. Off: simple models in the distance, as on the PS2; the default on handhelds |
| `drawdistance` | `LCS_DRAWDISTANCE` | percent, 50 to 200: up to where objects, people and cars are drawn |
| `pedestrians` | `LCS_PEDESTRIANS` | percent, 50 to 200: how many people are in the streets |
| `traffic` | `LCS_TRAFFIC` | percent, 50 to 200: how many cars are on the roads |
| `ps2graphics` | `LCS_PS2GRAPHICS` | what the PS2 does to the whole picture; off: none of the next five, and no trails |
| `ps2resolution` | `LCS_PS2RESOLUTION` | drawn with 640 x 448 pixels |
| `glow` | `LCS_GLOW` | bright parts shine |
| `colourfilter` | `LCS_COLOURFILTER` | softer, in the colour of the hour |
| `tvsoftening` | `LCS_TVSOFTENING` | 1: neighbouring lines blended, as the PS2's video output did; 2: as soft as on a television as well |
| `colours16bit` | `LCS_COLOURS16BIT` | 16 bit colours, dithered |
| `sharpscaling` | `LCS_SHARPSCALING` | pixels with hard edges |
| `mousesensitivity` | `LCS_MOUSESENSITIVITY` | percent |
| `mouseinvert` | `LCS_MOUSEINVERT` | on: the mouse forward looks down |
| `mouseaim` | `LCS_MOUSEAIM` | on: the mouse aims freely with every weapon that can be aimed. Off: the sight locks on to a person, as with a controller |
| `missionretry` | `LCS_MISSIONRETRY` | on: after a mission has failed, the game asks whether to try again |
| `menustyle` | `LCS_MENUSTYLE` | 0: the menu of the PC versions, 1: that of the PS2 |

## Folders

`src/` has the folders of reVC (`core`, `control`, `peds`, `vehicles`, `renderer` ...). In addition:

| | |
|---|---|
| `src/leeds`, `src/rsl` | base and render library of the original |
| `src/fakersl`, `src/rw` | stand in for that render library, on librw |
| `src/rsl/vu`, `src/math/VuCollision.dsm` | programs of the vector units in assembly language, as in the original, only for the comparison |
| `src/zlib` | zlib 1.2.2 as in the original, only for the comparison |
| `src/skel` | window, input, sound, files and memory card for the PC |
| `src/extras` | settings, menu pages, mouse, typed cheats and mission retry of the PC version |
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
