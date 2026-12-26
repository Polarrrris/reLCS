# reLCS

GTA: Liberty City Stories, decompiled from the PlayStation 2 version to C++, running natively on Linux (x86-64 and ARM64) and Windows with a Vulkan renderer.

This is a decompilation of the original executable, not a modification of reVC or of the earlier reLCS projects. The code was written from the machine code of the American version (SLUS-21423) and compared with it: **4,012 of 4,779 functions compile to the same instructions as the original** (289,990 of 582,411 instructions). The others were written from the same machine code, but still differ in their instructions. Names of functions and variables that the executable doesn't contain follow reVC where the game has the same thing.

- **Vulkan** through [librw](https://github.com/aap/librw), with the Vulkan backend of [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
- **The game at its original 30 Hz, the picture at the rate of the screen**: camera, people, vehicles and moving parts are interpolated
- **Wide screen**, or the original 4:3
- **A menu page for the picture** ("PS2 Graphics"): glow, colour filter, frame rate, resolution, screen shape, shaders
- Two ways of drawing: one that follows the PS2's graphics chip closely, and a short one for handhelds
- Sound, radio and saving as in the PS2 version
- The files of the PS2 disc are used as they are, without converting them

No game files, executables or saves are included. You need your own disc of the American PS2 version.

**Looking for the R36S / PortMaster package?** See [reLCS-PortMaster](https://github.com/Polarrrris/reLCS-PortMaster).

[繁體中文說明](#繁體中文說明)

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

The menu has a page for the picture: Display, "PS2 Graphics". The same and more is in `settings.txt` beside the saves (1 = on, 0 = off unless it says something else). A variable has priority over the file:

| Entry | Variable | |
|---|---|---|
| `widescreen` | `LCS_WIDE` | the picture fills the window; off: 4:3 |
| `framerate` | `LCS_FRAMERATE` | 30, 40, 60, 90 or 120; 0: that of the screen. The game itself always runs at 30 |
| `fullscreen` | `LCS_FULLSCREEN` | |
| `simpleshaders` | `LCS_SIMPLE` | the short way of drawing, for handhelds; from the next start. What was chosen in the menu has priority over the variable |
| `ps2graphics` | `LCS_PS2GRAPHICS` | what the PS2 does to the whole picture; off: none of the next four, and no trails |
| `glow` | `LCS_GLOW` | bright parts shine |
| `colourfilter` | `LCS_COLOURFILTER` | softer, in the colour of the hour |
| `tvsoftening` | `LCS_TVSOFTENING` | neighbouring lines are blended |
| `colours16bit` | `LCS_COLOURS16BIT` | 16 bit colours, dithered |
| `resolution` | `LCS_RESOLUTION` | 0: 640 x 448, 1: 1280 x 896, 2: that of the screen |
| `sharpscaling` | `LCS_SHARPSCALING` | pixels with hard edges |

## Folders

`src/` has the folders of reVC (`core`, `control`, `peds`, `vehicles`, `renderer` ...). In addition:

| | |
|---|---|
| `src/leeds`, `src/rsl` | base and render library of the original |
| `src/fakersl`, `src/rw` | stand in for that render library, on librw |
| `src/skel` | window, input, sound, files and memory card for the PC |
| `src/extras` | settings of the PC version |
| `pc/` | small helpers for the build: floating point as on the PS2 |
| `vendor/` | librw and glslang |

`package/` builds the downloads. `cmake/game_files.txt` lists the decompiled files; the others were written for this port. Addresses in comments are those of the original executable.

## Origin and credits

- Rockstar Leeds and Rockstar North made the game.
- [re3/reVC](https://github.com/halpz/re3) by aap, erorcun, Fire_Head, Nick007J, Serge, shfil and other contributors: names, class members and the structure of the source.
- [librw](https://github.com/aap/librw) by aap and contributors ([license](vendor/librw/LICENSE)), [glslang](https://github.com/KhronosGroup/glslang) ([license](vendor/glslang/LICENSE.txt)), [SDL2](https://www.libsdl.org).
- [Sanny Builder Library](https://library.sannybuilder.com): names of script commands.
- `src/libm`: mathematics of fdlibm, Copyright (C) 1993 by Sun Microsystems, Inc.

Like re3 and reVC, this code has no license:

> We don't feel like we're in a position to give this code a license.\
> The code should only be used for educational, documentation and modding purposes.\
> We do not encourage piracy or commercial use.\
> Please keep derivate work open source and give proper credit.

This project is unofficial, isn't connected to Rockstar Games or Take-Two, and gives no rights to the original game.

## 繁體中文說明

這是《GTA：Liberty City Stories》PS2 版的反編譯專案：從原版執行檔還原成 C++ 原始碼，可在 Linux（x86-64 與 ARM64）與 Windows 上原生執行，使用 Vulkan 繪圖。

它不是 reVC 或先前各個 reLCS 專案的修改版。程式碼是依照美版（SLUS-21423）的機器碼寫成，並逐一比對：**4,779 個函式中有 4,012 個編譯後與原版指令完全相同**（582,411 條指令中的 289,990 條）。其餘函式同樣依機器碼寫成，但編譯後的指令仍有差異。

這裡不含遊戲檔案、執行檔或存檔，請自備美版 PS2 光碟。R36S 等掌機請看 [reLCS-PortMaster](https://github.com/Polarrrris/reLCS-PortMaster)。

**下載即玩**（Windows、Linux 與 Steam Deck）：從 [Releases](https://github.com/Polarrrris/reLCS/releases) 下載 `reLCS-…-windows-x86_64.zip` 或 `reLCS-…-linux-x86_64.tar.gz` 並解壓縮，把自己的光碟映像（`.iso` 或 `.chd`）放進資料夾，執行 `play.exe` 或 `play.sh`。第一次啟動會自動匯入，需要 1.9 GB，之後就可以刪除映像。需要 Vulkan 驅動程式，以及 64 位元的 Windows 10／11，或 glibc 2.38 以上的 Linux（Ubuntu 24.04、Debian 13、SteamOS 3.7 或更新版本）。

**自行建置**：備妥 CMake、Ninja、GCC（含外掛標頭檔）、SDL2 與 zlib 的開發套件後執行 `./build.sh`，完成後會有 `build/reLCS`。不支援 Clang。`ARM64=1 ./build.sh` 會用 Docker 內的交叉編譯器建置掌機版。

**遊玩自行建置的版本**：把光碟裡的所有檔案複製到一個資料夾（含 `SYSTEM.CNF` 的那一層），不需要轉檔，然後執行：

```bash
mkdir -p ~/reLCS/saves
LCS_DATA=~/reLCS/disc LCS_SAVE=~/reLCS/saves build/reLCS
```

遊戲邏輯維持原本的 30 Hz，畫面則內插到螢幕的更新率。畫面設定在遊戲選單的 Display →「PS2 Graphics」頁：PS2 效果、更新率、解析度、畫面比例、著色器等；也可以改存檔旁的 `settings.txt`。Alt + Enter 可切換全螢幕。

**目前狀態**：自動測試會啟動各個任務、支線與其他活動，檢查有沒有當機或錯誤的記憶體存取；並不是每個任務都從頭玩到尾過。已在 Steam Deck 與 R36S 上實際玩過；Windows 版是新的，目前只在 Wine 裡測過，歡迎回報。開頭影片不會播放；只測試過美版。

**舊版 reLCS**（以 reVC 原始碼為基礎）已改名為 [reLCS-Legacy](https://github.com/Polarrrris/reLCS-Legacy)，它轉換過的遊戲檔與存檔不能用在這裡。
