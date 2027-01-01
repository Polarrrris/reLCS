GTA: Liberty City Stories for Windows, Linux and the Steam Deck, ready to play. You need the image of your own American PlayStation 2 disc (SLUS-21423) as an `.iso` or `.chd`; no game data is included.

1. Unpack the `windows` or the `linux` package and copy the image into the folder `reLCS`.
2. Start `play.exe` (Windows) or `play.sh` (Linux). The first start makes the game's files from the image and needs 1.9 GB; then you can delete the image.

Needs a 64-bit PC with a Vulkan driver, and Windows 10 or 11, or Linux with glibc 2.38 or newer (Ubuntu 24.04, Debian 13, SteamOS 3.7, or newer ones). To update, unpack the new version over the old one: game files, saves and settings stay.

So far the Windows version only ran in Wine on my side. The program isn't signed, so Windows may warn about it: "More info", "Run anyway". The movies at the start aren't played.

**New since the last test version, v1.0-test4**

*Mouse and keyboard*

- **The mouse looks around and aims directly**, the player can walk in every direction while he aims and fires, and it works in the menu and on the map. All keys can be changed, under Controls, KEYBOARD AND MOUSE. Controllers work as before.
- The cheats of the PC version of Vice City can be typed while playing; the [README](https://github.com/Polarrrris/reLCS#readme) has the list.

*Picture*

- **Houses and cars no longer change their shape while you drive towards them** (Display, GRAPHICS, DISTANT MODELS).
- **Road signs in the distance no longer flicker**, nor do the wheels of distant cars. Cables, poles and fences far away still can, because they are thinner than a pixel there: with ANTI-ALIASING at 4X (Display, GRAPHICS) most of that is gone. The next version is planned to solve this with multisampling (MSAA), which costs less.
- New settings for the draw distance, the number of people and the number of cars, 50 to 200 %, and for anti-aliasing.
- The menu has two pages for the picture: GRAPHICS and PS2 GRAPHICS. Your old settings are taken over.
- TV SOFTENING has three levels; PS2 is as soft as on the console now, in every window.
- Map, health, weapon and the rest stay at their corners in every window, 4:3 or wide, and the picture of the weapon no longer flickers outdoors.
- Loading pictures keep their shape instead of being stretched on wide screens.
- There is only one kind of shaders now, the fast one. The setting is gone.
- At high frame rates, more things move in every picture instead of 30 times a second: broken glass, the radar with everything on it, rain, the waves near the player, bullet trails and the reflection of the sun.
- At high frame rates, wide rear wheels no longer shrink for a moment when the suspension is pressed together (thanks to ZLau92).

*Playing*

- **After a failed mission the game asks whether to try again.** MISSION RETRY in Display turns that off.
- **When the game stops with an error, it now says so** and offers to open a report on GitHub that is already filled in. `log.txt` says where in the program it happened.

*Source*

- All functions of the game now compile to the same instructions as the original, and GitHub checks it after every change.

**Something is wrong, or it works well?** Please [tell me](https://github.com/Polarrrris/reLCS/issues/new?template=problem.yml): which system and graphics card you have, what you did and what happened, with `log.txt` from the game's folder (`import.txt` if making the game's files failed). Please don't attach game files or the disc image.

For the R36S and other handhelds with PortMaster, see [reLCS-PortMaster](https://github.com/Polarrrris/reLCS-PortMaster).

Built by GitHub from the source of this tag.
