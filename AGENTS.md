# Source rules

**Before any code is left out of this project, for whatever reason, the project's owner has to be asked.** That goes for people and for AI agents alike.

The rules are those of the [Hard Hitter Tennis project](https://github.com/lemiur/hard-hitter-tennis-decomp/blob/main/AGENTS.md). The most important ones, and what is different here:

- **What counts:** every instruction, every address and every constant is the original's (`python tools/compare.py`, exit code 0), and `build/bin/rules` has no [match] finding.
  Don't leave a function in `src/` that differs.
- **Names** are the recorded ones, odd spellings included.
- **Constants** have the names of the original's enums, which the debug info keeps for every file that included them, used or not. `include/constants.h` has those of several files, `include/opening.h` those
  that only opening/ has, and an enum of a single file stands in that file. Use a name only where the code shows that the number has that meaning: the bytes don't check it. `rules` (R5) reports a name in a
  file whose debug info doesn't have it.
- **Generated files:** `include/types.h`, `constants.h`, `functions.h`, `globals.h`, `opening.h` and the lists in `config/`. Change `tools/extract.py`, not the files.
- **opening/ (R1):** it was a program of its own, with other versions of PlayerData, Option_Data and `common`. `include/opening.h` has these, and its files include it in place of common.h.
- **Macros of our own** are in `include/library.h`, marked as ours, and used only where compiling confirms them.
- **The compiler's workarounds:** `"floats"` and `"loops"` in `config/toolchain.json` stand in for a release that isn't available. Don't work around them in the source: write the plain decimal (`0.1f`) and the
  plain loop. Compile only through `tools/build.py`, `tools/compare.py` or `match`.
- **Initial values of globals:** give a non-static global `= 0`, `= NULL` or `{ 0 }` only if the original did. Its debug record then stands before the file's first function; `match FILE.c` checks it (`VALUE`).
- **Empty tests (R17).** Where the original's instructions show the test, an empty `if` is genuine: write `// nothing under this test in the release` in the braces, and don't invent what stood there.
- **Empty tests and unreachable code that only the Japanese release shows (R17):** this compiler removed them, but their stack space is left. They count only if `config/older-tests.csv` lists the place, and the
  comment names the line of the Japanese release. `rules` accepts the listed places only, and `older check` compares the list with that release. The bytes prove the size of such a test, not its wording.
  The column `weaker` says where even the stack doesn't show it.
- **A call without a prototype (R25):** where the original had none in scope, the header's prototype gets another name around the include, with a `RULE-EXCEPTION: R25` and the evidence.
- **RenderWare** is older here than in Hard Hitter: `RpClumpGetFrame`, `RpAtomicGetFrame` and `RpAtomicGetGeometry` are functions, not macros, and animation goes through RpAnim and RpBone, not RpSkin.
- **Layout:** four spaces, the function's brace on its own line, other braces on the same line, always braced. The original's layout is unknown.
- **C dialect:** gnu89, declarations at the top of a block. Japanese strings are written in UTF-8.
- **Tools:** new ones in C. `tools/` comes from the Hard Hitter projects, so parts of it speak of those games, or of `HH_GAME`, which isn't needed here. The self-tests
  (`plant`, `rules --test`) are only there.
