# Fast Settings

The game starts faster with [Open San Andreas](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html).

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [Open San Andreas (OSA)](https://libertycity.net/files/gta-san-andreas/97979-open-san-andreas-interiors-in-the-style.html) 1.0.8.2, the build of 22 December 2026.

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Fast Settings/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## Details

This add-on shortens the start of the game with Open San Andreas (OSA). OSA asks Windows for each key of its settings, and Windows reads
the whole file again for each one. The time grows with the square of the number of places. We keep the files in memory and give OSA the
same texts and numbers. No file of OSA is changed.

- `settings_file.h` reads the files. The add-on `room-life` of the [walk-in rooms](https://github.com/Jorl17/gtasa-walk-in-rooms) uses it too.
- `fast_settings.c` puts our functions into the import table of `OSAScripts.asi`, before any of its code runs.
- `AppRecipes.FastSettings.log`, next to the add-on, says how long OSA took and how many questions we answered.

### Install

Put the add-on in its own folder in `modloader`, without a priority in `modloader.ini`. OSA has priority 55, and folders without a number
have 50, so Mod Loader loads ours first. When the log says that OSA was loaded before us, everything works as without the add-on, but
the start is slow.

### Build and test

`sh build.sh` requires llvm-mingw (i686) in PATH.

- `test_settings_file.exe <INI files with full paths>` compares our answers with those of Windows for every key of the files.


## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
