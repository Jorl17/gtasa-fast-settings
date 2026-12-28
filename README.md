# Fast Settings

Makes the game start faster with [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html). The settings files of that mod take several seconds to read, and much longer when you add more places to it. With this add-on it takes a fraction of a second.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.FastSettings.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Fast Settings`, and copy `AppRecipes.FastSettings.asi` into it. Do not give this folder a priority in `modloader.ini`. [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) has priority 55 there and folders without a number have 50, so ours is loaded first, which is necessary.
4. Start the game. Then open `AppRecipes.FastSettings.log`, which is in the same folder. A line with `Open San Andreas is loaded` contains how long that took and how many settings we answered. When the log says that [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) was loaded before us, the game works as without the add-on.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) uses the Windows functions `GetPrivateProfileStringA` and `GetPrivateProfileIntA` for its settings. Windows reads the whole file again for every single key, so the time grows with the square of the number of places.

**The fix.** We put two other functions into the import table of `OSAScripts.asi` in memory, before any code of that file runs. We read each file once, keep it in memory and return the same texts and numbers as Windows. No file of [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) is changed.

We answer only for `OSAScripts.ini`, `scripts.osaini`, `OSAScripts.Burglary.ini`, `burglary.osaini` and `OSAAddon.ini`. For all other files, and for unusual values such as text in quotes, we call Windows as before. When a file changes while the game runs, we read it again.

- `settings_file.h` reads the files. The [Room Life](https://github.com/Jorl17/gtasa-walk-in-rooms/tree/main/room-life) add-on of [Walk-in Rooms](https://github.com/Jorl17/gtasa-walk-in-rooms) contains the same code.
- `fast_settings.c` replaces the two functions.

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test compares our answers with those of Windows, first for a small file with difficult cases and then for every key of the files that you give it. Use full paths:

    test_settings_file.exe <INI file>...

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
