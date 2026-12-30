**This is a test version. Reports are welcome, also when everything works.**

- **Windows:** so far it only ran in Wine, where the game did the same as on Linux in every picture that was compared. Nobody has tried it on a real Windows PC yet: graphics drivers, sound and controllers there are unknown. The program isn't signed, so Windows may warn about it: "More info", "Run anyway".
- **Linux and Steam Deck:** the game itself was played on a Steam Deck, but not this package.

**New since v1.0-test4**

- **When the game stops with an error, it now says so**, at any time and not only at the start, and offers to open a report on GitHub that is already filled in. `log.txt` says where in the program it happened.
- At high frame rates, wide rear wheels no longer shrink for a moment when the suspension is pressed together (thanks to ZLau92).
- **Two menu pages for the picture**, both in Display: Graphics (screen shape, resolution, frame rate, scaling, shaders) and PS2 Graphics (the effects of the console). Your old settings are taken over.
- Map, health, weapon and the rest stay at their corners in every window, 4:3 or wide.
- The picture of the weapon no longer flickers outdoors.

**New since v1.0-test3**

- When a save can't be written because the disk is full or the file can't be made, the old save now stays. In v1.0-test3 it could still be lost in these two cases, on every system.

**New since v1.0-test2**

- **Windows: saving works again.** In v1.0-test2 the new save wasn't finished and the old one was deleted.
- In rare cases, parts of the city could be drawn wrongly when many of them were loaded at once.
- Light on the ground could be missing for a moment.
- A few reads and writes outside of tables, some of them already in the original, are gone.

Please [report what you see](https://github.com/Polarrrris/reLCS/issues/new?template=problem.yml): which system and graphics card you have, what you did and what happened, with `log.txt` from the game's folder (`import.txt` if making the game's files failed). Please don't attach game files or the disc image.

---
