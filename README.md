# reLCS

reLCS (GTA Liberty City Stories, reverse engineered) for Linux and handhelds, with SDL2 and librw's
Vulkan renderer. Built on [reLCS-PS3](https://github.com/stingziz0u/reLCS-PS3), the most complete
reLCS today: it has the fixes of the reStories and Nintendo 3DS ports and many of its own, and the
game can be finished at 100% on a PS3. This repository keeps that work and adds what a PC or an
ARM handheld needs:

- **SDL2** platform layer and input (from [nosro1/re3](https://github.com/nosro1/re3) `miami-sdl2`):
  game controllers, KMS/DRM without a desktop, no X11 needed.
- **Vulkan** renderer: `vendor/librw` is [librw-vulkan](https://github.com/Polarrrris/librw-vulkan)
  (aap/librw with a Vulkan backend), with the PS3 port's librw changes re-applied, so OpenGL / OpenGL ES
  (GL3) and the PS3 build still work.
- **CMake** build for Linux (x86_64, aarch64). Premake stays for Windows and the PS3.
- The PS3-only code of reLCS-PS3 kept behind `__PS3__`, so the PC targets build again.
- With SDL2, Classic controls and the free camera by default: the player turns to where he walks and
  the right stick turns the camera, as on the PS2 (the mouse camera strafes). Both are in the menu.

Played on Linux x86_64 with GLFW/GL3 and SDL2 + OpenGL ES, and on the R36S (aarch64, Mali-G31) with
SDL2 + Vulkan and SDL2 + OpenGL ES. Saves use the game's native layout, as on the 3DS and PS3, and
move between PC and the R36S. For the R36S / PortMaster package, see [reLCS-vulkan](https://github.com/Polarrrris/reLCS-vulkan).

No game data is included.

## Game data

reLCS uses the **PS2** version of Liberty City Stories (USA, SLUS-21423), converted with the
[reLCS Asset Converter](https://github.com/knackers4/res/releases/download/relcs/reLCSAssetConverter.exe).
The converter is a Windows program; on Linux it runs with Wine. If it says a folder doesn't exist,
map short drive letters for the input and output instead of long `Z:\` paths:

```sh
ln -s /path/to/extracted-ps2-disc ~/.wine/dosdevices/d:
ln -s /path/to/output             ~/.wine/dosdevices/e:
```

A CHD of the disc can be turned into an ISO with `chdman extractcd` (the data track is MODE1/2048,
so the `.bin` is the ISO), and the ISO extracted with `7z x`. Put the reLCS binary in the converter's
output folder and run it from there.

## Build

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_C_FLAGS="-fno-strict-aliasing -fwrapv" \
  -DCMAKE_CXX_FLAGS="-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks" \
  -DLIBRW_PLATFORM=GL3 -DLIBRW_GL3_GFXLIB=SDL2 -DLIBRW_GL3_VULKAN=ON -DLIBRW_TOOLS=OFF
cmake --build build -j
```

- OpenGL ES instead of Vulkan: `-DLIBRW_GL3_VULKAN=OFF -DLIBRW_FORCE_GLES=ON`.
- The flags `-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks` are needed with newer
  compilers, or the game scripts break.
- aarch64: cross-compile with a toolchain file and a Debian 13 sysroot (SDL2, Vulkan, OpenAL, mpg123).
- Dependencies: SDL2, OpenAL, mpg123, Vulkan headers/loader (glslang and VMA are built in).

The GLFW build (`-DLIBRW_GL3_GFXLIB=GLFW`, or premake) reads the keyboard through X11: on a Wayland
desktop run it with `env -u WAYLAND_DISPLAY` so GLFW uses XWayland.

## Known issues

- Thin dark lines between road pieces (also in the GLFW / OpenGL build). reLCS-PS3 fixed several
  road issues in its RSX renderer, which the PC renderers don't have yet.
- The final mission's "Chase" music (an addition of the 3DS port) is off: there is no OpenAL stream
  for it yet. The finale's other fixes run.
- reLCS itself is unfinished: expect bugs.

## Credits

- The [re3 team](https://github.com/GTAmodding/re3) for re3/reVC/reLCS, the reStories team for
  [reStories](https://github.com/knackers4/res) and its asset converter.
- Epic0522 for the reLCS fixes of the [Nintendo 3DS port](https://github.com/Epic0522/REGTA-3DSPort-Complete).
- stingziz0u for [reLCS-PS3](https://github.com/stingziz0u/reLCS-PS3); its README is kept as
  [README.ps3.md](README.ps3.md), the reStories README as [README.res.md](README.res.md).
- Nosro for the SDL2 port of re3/reVC ([nosro1/re3](https://github.com/nosro1/re3)).
- aap for [librw](https://github.com/aap/librw).

## License

The re3 team doesn't give this code a license: use it only for educational, documentation and modding
purposes, keep derivative work open source and give credit. Grand Theft Auto: Liberty City Stories is
© Rockstar Games / Take-Two Interactive. This project is not affiliated with or endorsed by Rockstar
Games or Take-Two Interactive. The libraries in `vendor/` keep their own licenses.

## AI disclosure

The changes in this repository were written with Claude (Anthropic); testing was done on real
hardware.
