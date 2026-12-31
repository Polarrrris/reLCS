# Comparing the source with the original program

`compare.py` compiles the files of the game with the PS2 compiler of that time, built from source, and compares every function with the executable of the disc. `join.py` puts all of them together into the whole executable. You need Linux on x86-64, Python 3.8 or newer, and `SLUS_214.23` from your own copy of the American version. Building the compiler needs Git, Make, Bison and a GCC for C and C++ that can also build 32-bit programs: `sudo apt install git make bison g++ gcc-multilib` on Debian and Ubuntu.

```sh
tools/setup.py                               # once: builds compiler and assembler in tools/local, 1 to 5 minutes
tools/compare.py path/to/SLUS_214.23         # everything, well under a minute
tools/compare.py path/to/SLUS_214.23 Ped -v  # one file, with the instructions that differ
tools/join.py path/to/SLUS_214.23            # the whole executable, byte by byte
tools/join.py                                # without the game: with checksums
```

With the Python package `capstone`, `-v` shows the instructions as text and not only as numbers. The exit code is 0 only if nothing differs.

## What is compared

- **Instructions** of the 4,993 functions in `functions.csv`; 97 of them are functions that the compiler makes to set up global variables.
- **Addresses.** A call has to go to the right function, and a name has to stand for the same address in all files.
- **Data that these functions use**: constants, strings, tables of `switch`, first values of variables.

| Output | Meaning |
|---|---|
| `DIFFERENT` | the instructions of a function are not the same |
| `MISSING` | a function of the table is not in its file (renamed, moved, or its parameters changed: the names in the table contain them) |
| `NOT COMPILED` | the file has an error for this compiler |
| `ADDRESS/DATA` | the instructions are the same, but a call, a variable or a value is another one |
| `PADDING` | only with `-v`: only the `nop`s that the assembler adds are at other places. They show where a line of the source ends and which small functions are inline. 4,990 of the 4,993 functions have them at the same places, and the others don't count as an error |

`functions.csv` holds address, number of instructions, file and name (as GCC 2.95 writes it) of each function, and its checksum.

Not compared: Sony's libraries and the C library, and variables that no compared function uses; `join.py` looks at the variables too.

In three functions our assembler puts one `nop` more than the original has (`EXTRA_NOPS` in `join.py`, which leaves them out). Why is not known yet.

The source files are divided as in the original: each one is a contiguous piece of the executable. The variables of a file stand in the order of the original too: the compiler writes a variable with a first value where it is defined, and the others in the order in which they are first declared. That is why some files declare a variable with `extern` far above its definition.

The files listed in `not_built.txt` are not needed for playing, so the build leaves them out and only the tools here compile them: the player of the films, drivers of the console, Sony's DMA debugger, the programs of the vector units and zlib (the build takes that of the system). Sony's debugger and zlib are C and not C++. `include/` has the few declarations of the C library that both need; they are ours and hold only what is used.

## The whole executable

`join.py` does the work of the linker: it takes everything that the compiler makes from the source, puts it at its place, fills in all addresses and compares each byte. **The joined file is identical to the original.** That says that nothing of what the source gives is wrong; it does not say that the source is complete. What is missing is copied from your `SLUS_214.23`, and the tool counts it:

| Part | Bytes | From the source |
|---|---|---|
| `.text`, code | 2,647,524 | 92.7 % |
| `.vutext`, `.vudata`, programs of the vector units and their data | 33,376 | 100 % |
| `.data`, variables with a first value | 95,564 | 80.9 % |
| `.rodata`, constants and strings | 168,136 | 83.7 % |
| `.sdata`, small variables and strings | 42,180 | 76.7 % |
| together | 2,986,780 | 91.7 % |

What is copied: Sony's libraries and the C library (about 177,000 bytes at the end of the code and 31,000 of variables and constants), the remains of functions that the linker removed (their last instruction and their strings), constants and strings that nothing uses, and the strings of about 100 files of which the linker kept nothing else. `-v` lists each place, `-o FILE` writes the joined file.

Many files of `src/` include `tostring.h` or `illegalcopy.h` without using them. That is what the original did: the compiler writes the strings of inline functions into every file that includes them, so they show which headers a file had. The numbers of bits at the end of the constants of 87 files come from `<limits>` of STLport, which `tostring.h` includes. `bad_alloc` stands at the start of every C++ file: `compare.py` includes `src/leeds/badalloc.h` everywhere, the build doesn't need it. A few of these includes are only likely: between two files with constants of their own, the strings don't say which of the files in between they belong to.

### Without the game

`join.py` without a program compares every piece, a function or a part of the variables and constants, with its checksum in `pieces.csv`. That finds the same mistakes, but it can only say which piece differs and not how. GitHub does this after every change of the source ([`matching.yml`](../.github/workflows/matching.yml)). `NEW PIECE` and `MISSING` together at one address mean that its length has changed. When more of the executable comes from the source, `join.py path/to/SLUS_214.23 --record` writes the table again; it does so only if the joined file is identical. `compare.py` works without a program too, with the checksums of the functions in `functions.csv`.

`layout.csv` says where each piece of the variables and constants, and of the programs for the vector units, stands: address, size, offset in the section of the object file, section, file. `symbols.csv` holds the addresses of the names that the source only uses: functions of the libraries, and variables without a first value that the linker put together from all files.

## The programs of the vector units

Beside its main processor the PS2 has two vector units with instructions of their own. The game has 13 files of programs for them: `src/rsl/vu/*.dsm` transform, light and clip the vertices of everything that is drawn and test what can be seen, `src/math/VuCollision.dsm` tests lines and spheres against triangles. Such programs were written in assembly language, two instructions for each step, so unlike the rest of the source these files follow the original instruction by instruction. The names, the comments and the division into files are ours; the borders of the files follow from their data areas, which fill `.vudata` without a gap. The build doesn't use them: it has shaders and C++ code that do the same.

`vuas.py` is a small assembler for them. The syntax is that of `dvp-as`, the assembler of the development tools and of ps2dev. One thing is added: the name of a place in `.vudata` stands for its address in the memory of the vector unit. `src/rsl/vu/vudata.inc` describes that memory.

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

The executable contains no list of its functions. `names.csv` says for each of the 4,993 functions where the name in this source comes from:

| `source` | Functions | Meaning |
|---|---|---|
| `Android` | 3,933 | The Android version of Liberty City Stories still has the names of its functions with class and parameters, and one of them has this class and name. For 3,442 of them a comparison of the code of both versions also gives this function. `by name only`: no such proof, because the function is too short, or the versions differ too much |
| `Android, other class` | 10 | The same, but there the function belongs to another class (`note`) |
| `reVC` | 107 | From re3/reVC |
| `library` | 50 | STLport and zlib, from their public source |
| `executable` | 2 | From a text in the executable |
| `compiler` | 109 | Made or named by the compiler |
| `ours` | 743 | Named by us after what the function does. The original name is not known |
| `none` | 39 | No name yet, only the address |

`address` is that in the American version (SLUS-21423), `function` the name as GCC 2.95 writes it. `class` says the same for the name of the class; constructors and destructors are named after it. "other parameters there" marks where the parameters are not those of the Android version. Names of variables and members are not listed.
