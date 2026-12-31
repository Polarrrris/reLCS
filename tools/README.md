# Comparing the source with the original program

`compare.py` compiles the files of the game with the PS2 compiler of that time, built from source, and compares every function with the executable of the disc. You need Linux on x86-64, Python 3.8 or newer, and `SLUS_214.23` from your own copy of the American version. Building the compiler needs Git, Make, Bison and a GCC for C and C++ that can also build 32-bit programs: `sudo apt install git make bison g++ gcc-multilib` on Debian and Ubuntu.

```sh
tools/setup.py                               # once: builds compiler and assembler in tools/local, 1 to 5 minutes
tools/compare.py path/to/SLUS_214.23         # everything, well under a minute
tools/compare.py path/to/SLUS_214.23 Ped -v  # one file, with the instructions that differ
tools/compare.py                             # without the game: with checksums
```

With the Python package `capstone`, `-v` shows the instructions as text and not only as numbers. The exit code is 0 only if nothing differs.

## What is compared

- **Instructions** of the 4,992 functions in `functions.csv`; 97 of them are functions that the compiler makes to set up global variables.
- **Addresses.** A call has to go to the right function, and a name has to stand for the same address in all files.
- **Data that these functions use**: constants, strings, tables of `switch`, first values of variables.

| Output | Meaning |
|---|---|
| `DIFFERENT` | the instructions of a function are not the same |
| `MISSING` | a function of the table is not in its file (renamed, moved, or its parameters changed: the names in the table contain them) |
| `NOT COMPILED` | the file has an error for this compiler |
| `ADDRESS/DATA` | the instructions are the same, but a call, a variable or a value is another one |
| `PADDING` | only with `-v`: only the `nop`s that the assembler adds are at other places. They show where a line of the source ends and which small functions are inline. 4,989 of the 4,992 functions have them at the same places so far, and the others don't count as an error yet |

`functions.csv` holds address, number of instructions, file and name (as GCC 2.95 writes it) of each function, and its checksum.

### What is not compared yet

Every function of the game has its source here. What the executable has besides is the start-up code, Sony's libraries and the C library, which are not part of this source, and the last instructions of functions that the linker removed. The source files are divided as in the original: each one is a contiguous piece of the executable. The variables of a file stand in the order of the original too: the compiler writes a variable with a first value where it is defined, and the others in the order in which they are first declared. What is still missing is some unused data and strings between them, and the whole executable hasn't been put together and compared yet.

The programs of the vector units are here too (`src/rsl/vu/*.dsm`, `src/math/VuCollision.dsm`, 13 files), with a small assembler for them, `vuas.py`, but `compare.py` doesn't look at them. They were written in assembly language, two instructions for each step, so unlike the rest of the source these files follow the original instruction by instruction. The names, the comments and the division into files are ours.

The files listed in `not_built.txt` are not needed for playing, so the build leaves them out and only `compare.py` compiles them: the player of the films, drivers of the console, Sony's DMA debugger, the programs of the vector units and zlib (the build takes that of the system). Sony's debugger and zlib are C and not C++. `include/` has the few declarations of the C library that both need; they are ours and hold only what is used.

### Without the game

`compare.py` without a program compares each function with its checksum in `functions.csv`. The checksum covers the instructions, the functions that are called, and constants that are read directly; not names of variables, their first values or tables of `switch`. It says which function differs and not how. GitHub does this after every change of the source ([`matching.yml`](../.github/workflows/matching.yml)). `compare.py path/to/SLUS_214.23 --record` writes the checksums again; it does so only if nothing differs.

## The compiler

The game was built with a build of GCC 2.95.3 for the PS2 that we don't have. SN Systems' build 1.36 is the nearest one we know of. Joseph DiGiovanni has reconstructed its source ([ps2-gcc](https://github.com/Joseph-DiGiovanni/ps2-gcc)) and written an assembler that follows SN's ([ps2eeas](https://github.com/Joseph-DiGiovanni/ps2eeas)). `setup.py` downloads one fixed commit of each, applies `compiler.patch` to the compiler and builds both as Linux programs.

The patch is that of [reVCS](https://github.com/Polarrrris/reVCS): the two games show the same differences between build 1.36 and their compiler.

| Difference | Where |
|---|---|
| One rule about which memory accesses may touch the same variable (a plain variable and a structure whose address changes) is not used | `alias.c` |
| Functions with arguments on the stack save registers with 16 bytes each and not 8 | `mips.c` |
| Constants are moved out of loops a little less often, as if one register fewer were free. The files in `register_count_64.txt` are compiled without this change (`-floop-registers-64`); why the game has both is not known | `loop.c` |
| A structure of 8 bytes that is only aligned to 4 is loaded in two halves | `mips.md` |
| Two equal constants of different width (a byte and a word, for example) are not moved out of a loop as one | `loop.c` |

These changes are what the code of the game shows, not SN's own source, which we don't have. The patch also corrects one place in `mips.c` that used a value of the function before.

Unlike Vice City Stories, this game keeps variables of up to 8 bytes in the area around `$gp` (`-G8`) and has one copy of an inline function in each file that needs it. It was compiled with `-g` too, which only moves `nop`s.

`tools/setup.py --binaries` takes SN's own Windows programs instead and gives the same result. It downloads them and `wibo`, which runs them on Linux, and makes the same changes in a few bytes of the programs, except for the saved registers: `stackframe.py` changes those in the assembly text. `tools/setup.py` without the option goes back to the programs built from source.

The repository contains none of the game, and of the compiler only the patch, which is under the GPL like GCC itself.

## Where the names of the functions come from

The executable contains no list of its functions. `names.csv` says for each of the 4,992 functions where the name in this source comes from:

| `source` | Functions | Meaning |
|---|---|---|
| `Android` | 3,932 | The Android version of Liberty City Stories still has the names of its functions with class and parameters, and one of them has this class and name. For 3,442 of them a comparison of the code of both versions also gives this function. `by name only`: no such proof, because the function is too short, or the versions differ too much |
| `Android, other class` | 10 | The same, but there the function belongs to another class (`note`) |
| `reVC` | 107 | From re3/reVC |
| `library` | 50 | STLport and zlib, from their public source |
| `executable` | 2 | From a text in the executable |
| `compiler` | 109 | Made or named by the compiler |
| `ours` | 743 | Named by us after what the function does. The original name is not known |
| `none` | 39 | No name yet, only the address |

`address` is that in the American version (SLUS-21423), `function` the name as GCC 2.95 writes it. `class` says the same for the name of the class; constructors and destructors are named after it. "other parameters there" marks where the parameters are not those of the Android version. Names of variables and members are not listed.
