# zlib 1.2.2

The files of zlib that the game uses to unpack data: Copyright (C) 1995-2004 Jean-loup Gailly and Mark Adler ([zlib.net](https://zlib.net), licence: at the start of `zlib.h`). `tools/compare.py` compares them with the original; the build takes zlib from the system.

One file is changed, `zutil.c`: `zcalloc` and `zcfree` use the game's own memory functions, as in the original. The others are as released.
