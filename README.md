# Go Go Golf (Europe) decompilation

A byte-matching decompilation of **Go Go Golf (Europe)**, PlayStation 2, SLES-51055.
The game came out in Japan two years earlier, in August 2000, as Magical Sports Go Go Golf (SLPS-20037).

**Progress:** all 1,494 functions of the game's own code compile to the original's bytes (688,080 bytes).
The disc shipped unoptimised and with its debug info, so types, names and source files are the originals.

docs/open-questions.md says what the bytes don't settle.

No executable, picture, sound or other file from a disc is in this repository, and neither is a compiler. You need your own copy of the
game. This is an unofficial project, not connected with the game's developer or publishers.

## Setup

1. Put your disc's `SLES_510.55` in `orig/`. SHA-1: `656c1486bc00b452b55467aa11bf09e647f2eed7`
2. Get `ee-gcc2.96` and `ee-gcc2.9-991111` from [decompme/compilers](https://github.com/decompme/compilers), each in a folder of its name
   under `~/ps2-compilers`. For another place, change `config/toolchain.json` or set `HH_COMPILERS`.
   They are Linux programs. On Windows the scripts run them through WSL, so the folder is in WSL, too.
3. Run `python tools/extract.py`, then `python tools/compare.py`.
4. Build the C tools with the host `gcc`: `make -C tools`, on Windows `wsl.exe -e make -C tools`. They go to `build/bin/`.

You need Python 3.9 or later. `pip install capstone` adds instruction text to the listings.

## Commands

Run them from the top of the repository. On Windows, put `wsl.exe -e` in front of the C tools (those in `build/bin/`).

```
python tools/compare.py              the check: build what changed and compare every function; exit code 0 if all are the same
python tools/build.py --types        the size and layout of every type
python tools/show.py NAME            the original's lines, locals and instructions
build/bin/match NAME                 what differs, by statement. FILE.c gives one line for each function
build/bin/draft NAME                 a machine-made draft from the executable's code and debug info
build/bin/near NAME                  similar functions
build/bin/rules                      check src/ against the source rules
build/bin/older NAME                 the Japanese release's version, line by line. Needs its SLPS_200.37 in orig/
build/bin/older check                does the Japanese release have the tests that config/older-tests.csv lists?
```

## Compiler

| | |
|---|---|
| Compiler | Sony EE GCC 2.96 (`2.96-ee-001003-1`), C, with two workarounds |
| Assembler | the one from `2.9-ee-991111` |
| Compiler flags | `-O0 -g -G8 -fno-common` |
| Assembler flags | `-g -G8` |
| Source encoding | UTF-8 here, converted to Shift-JIS for the compiler |

The game was probably built with another 2.96 release, which isn't available. Two settings in `config/toolchain.json` make up for the difference: `"floats"` rounds decimal constants to the nearest value, and
`"loops"` pads very short loops to 9 instructions. Each build changes a temporary copy of the compiler and leaves yours alone. Tested over 1,481 machine-made drafts:

| setting | functions that match |
|---|---|
| both workarounds | 1,191 |
| without the one for floats | 1,130. 61 are lost and none is gained |
| without the one for loops, or with 8 or 10 instructions | 1,177. 14 are lost and none is gained |

[Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp#compiler) has the same recipe and more of the evidence; `tools/cc.sh` has the places.

## Layout

| Path | |
|---|---|
| `src/` | the decompiled C, in the original's folders. `opening/` was a program of its own: the menus, the tournaments and the memory card. `kernelRW/` was next to the game's folder |
| `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `opening.h` | generated from the debug info; don't edit |
| `include/library.h` | the library functions the game calls, written by hand from their public interfaces, and the macros |
| `config/` | the compiler settings, and generated lists of every function, variable and symbol |
| `config/older-tests.csv` | the empty tests and unreachable code that only the Japanese release shows (AGENTS.md) |
| `tools/` | the build, the comparison and the drafting tools, from the Hard Hitter projects. [Hard Hitter Tennis](https://github.com/lemiur/hard-hitter-tennis-decomp) has their self-tests |
| `docs/idioms.md` | which C gives which instructions with these compilers |
| `docs/open-questions.md` | what the bytes don't settle, by file |
| `AGENTS.md` | the source rules |

**Left out:** libpng and zlib, 19 files of `kernelRW/`. They are public source.

## Open

- The constants have their recorded names, but the bytes can't show whether a name is the right one at each place.
- The game was never run for this project. What the comments say about screens, sounds and bugs comes from reading the code.
- There is no link step: functions are compared one by one, and no complete executable is built.
- RenderWare, Sony's libraries and the C library are not part of the functions counted here.

## Related projects

Hard Hitter is a tennis series by the same studio. It shares modules, such as memory, sprites and textures, and most of these tools.

| Release | Repository |
|---|---|
| Magical Sports Go Go Golf, Japan (SLPS-20037), the older state of the same source | [go-go-golf-japan-decomp](https://github.com/lemiur/go-go-golf-japan-decomp) |
| Hard Hitter Tennis, USA (SLUS-20568) | [hard-hitter-tennis-decomp](https://github.com/lemiur/hard-hitter-tennis-decomp) |
