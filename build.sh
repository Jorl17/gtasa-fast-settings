#!/bin/sh
# Builds AppRecipes.FastSettings.asi and its test. The compilers of llvm-mingw must be in PATH.
set -e
cd "$(dirname "$0")"
i686-w64-mingw32-clang -O2 -Wall -Wextra -Werror -shared -static -s -o AppRecipes.FastSettings.asi fast_settings.c
i686-w64-mingw32-clang -O1 -Wall -Wextra -static -o test_settings_file.exe test_settings_file.c
