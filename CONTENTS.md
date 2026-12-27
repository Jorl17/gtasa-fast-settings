# App Recipes Fast Settings 1.0.0

Shortens the start of the game with Open San Andreas (OSA) 1.0.8.2. OSA asks Windows for each key of its settings, and Windows reads the
whole file again each time. We keep the files in memory and give OSA the same texts and numbers.

In the test copy since 27 December 2026.

## Files

The folder `App Recipes Fast Settings` goes into `modloader`:

| File | Content |
|---|---|
| `AppRecipes.FastSettings.asi` | the add-on, built from `fast_settings.c` and `settings_file.h` |
| `App Recipes build.txt` | name, version, author and description |

It has no settings. It writes `AppRecipes.FastSettings.log` next to itself.

It must have no priority in `modloader.ini`. OSA has 55 there, and folders without a number have 50, so Mod Loader should load ours first.
That order was not tested in the game yet. If OSA is loaded first, the log says so, and the game starts as without the add-on.

## What it changes

When Windows has loaded `OSAScripts.asi`, we put our functions in the place of `GetPrivateProfileStringA` and `GetPrivateProfileIntA`, only for
this plugin and only in memory. We answer for these files: `OSAScripts.ini`, `scripts.osaini`, `OSAScripts.Burglary.ini`, `burglary.osaini` and
`OSAAddon.ini`. Windows still answers for every other file, and for values that `settings_file.h` does not treat as plain. When a file changes
while the game runs, we read it again after at most half a second.

To remove the add-on, delete its folder. Saved games do not depend on it.

## Measured without the game, with the code of OSA

| Settings | Before | With the add-on |
|---|---|---|
| those of OSA itself | 4.2 s | 0.01 s |
| 42 of our places | 1.1 s | 0.01 s |
| 300 places | 28 s | 0.04 s |
| 1,000 places | not measured, more than 50 s | 0.14 s |

## Build and test

`README.md` has the commands. `test_settings_file.exe` compares every key of the real files with the answer of Windows.
