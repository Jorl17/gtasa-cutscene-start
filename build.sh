#!/bin/sh
# Builds AppRecipes.CutsceneStart.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.CutsceneStart.asi cutscene_start.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -Wl,--image-base=0x400000,--no-dynamicbase -o test_cutscene_start.exe test_cutscene_start.c
