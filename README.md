# Cutscene Start

A cutscene and its sound begin when the game draws smoothly, so a slow first picture does not cut off the beginning.

An add-on for GTA San Andreas. It is part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game. That repository lists all the parts.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). Other versions have other addresses, and Steam and Rockstar copies must be downgraded first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).

## Install

1. Install everything under "What you need".
2. Build the add-on, see "Build". There are no ready builds here yet.
3. Close the game and put the `.asi` file into a new folder in `modloader`, for example `modloader/Cutscene Start/`.
4. Start the game. The `.log` file next to the add-on says whether it works. To remove the add-on, delete the file again.

I install my own setup with [App Recipes](https://github.com/Jorl17/app-recipes), my personal tool that puts a whole modded game together from a recipe. You do not need it for this add-on.

## How it works

AppRecipes.CutsceneStart.asi 1.0.0: cutscenes start at their beginning, in GTA San Andreas 1.0 US.

The game starts the clock and the sound of a cutscene, and then draws it for the first time. With our mods, that first picture
can take several seconds. The clock counts that time, and the sound continues, so the beginning is never shown.

We hold the clock at 0 and start the sound only when the game draws at its usual speed. The camera and the people in a
cutscene follow the same clock, so everything stays in step.

AppRecipes.CutsceneStart.log, next to the .asi, contains how long each cutscene waited.

## Addresses

What we read, call or change in `gta_sa.exe` 1.0 US, with the names from the source:

| Address | Name | |
|---|---|---|
| `0x53BF28` | `CUTSCENE_UPDATE_CALL` | in CGame::Process |
| `0x5B1799` | `PLAY_SOUND_CALL` | in CCutsceneMgr::Update, after the clock is set to 0 |

## Build

`sh build.sh`, with the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) (i686) in `PATH`.

Tests: `test_cutscene_start.c`. The comment at the top of each one says how to run it.

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods to their authors. This project has no connection to them.
