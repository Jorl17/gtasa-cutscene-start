# Cutscene Start

Cutscenes start at their beginning. With many mods, the first picture of a cutscene can take several seconds, and then you miss the start of the scene and the sound. With this add-on, the scene and the sound wait until the game runs smoothly.

This is one part of [my custom GTA San Andreas mod set](https://github.com/Jorl17/gtasa-mods), the way in which I play the game.

## What you need

- GTA San Andreas **1.0 US** (`gta_sa.exe`). If you have the Steam or the Rockstar version, downgrade it to 1.0 US first.
- [Mod Loader](https://github.com/thelink2012/modloader) and an [ASI loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader).
- [llvm-mingw](https://github.com/mstorsjo/llvm-mingw), to build the add-on. There is no finished file to download yet.

## Install

1. Install everything under "What you need".
2. Download this repository and build the add-on, see [Build and tests](#build-and-tests). You get the file `AppRecipes.CutsceneStart.asi`.
3. Close the game. Make a new folder in `modloader`, for example `modloader/Cutscene Start`, and copy `AppRecipes.CutsceneStart.asi` into it.
4. Start the game. Then open `AppRecipes.CutsceneStart.log`, which is in the same folder. The line `1.0.0 on.` means that the add-on works.

To remove the add-on, delete that folder.

I normally install my whole game with [App Recipes](https://github.com/Jorl17/app-recipes), my personal installer. You do not need it here.

## How it works

**The problem.** The game starts the clock and the sound of a cutscene first and draws the first picture afterwards. When that picture takes several seconds, the clock counts them and the sound goes on, so the beginning is never shown.

**The fix.** We keep the clock at 0 and do not start the sound until two frames in a row took less than 0.1 seconds each. The camera and the people follow the same clock, so picture and sound stay together. After 15 seconds we start in any case. When you skip the cutscene, we stop waiting.

In the log, you find how long each cutscene waited, and the longest frame.

### Addresses in gta_sa.exe 1.0 US

We read, call or change these addresses:

| Address | Name in the source | What it is |
|---|---|---|
| `0x53BF28` | `CUTSCENE_UPDATE_CALL` | in CGame::Process |
| `0x561B10` | `TIMER_UPDATE` | CTimer::Update |
| `0x5B1799` | `PLAY_SOUND_CALL` | in CCutsceneMgr::Update, after the clock is set to 0 |
| `0xB5F851` | `IS_RUNNING` | whether a cutscene is running |
| `0xBC3F0C` | `NAME` | the name of the cutscene |

## Build and tests

Put the `bin` folder of [llvm-mingw](https://github.com/mstorsjo/llvm-mingw) in `PATH` and run this in a shell such as [Git Bash](https://git-scm.com/downloads):

    sh build.sh

The test runs the cutscene and timer code of your own `gta_sa.exe` through the first scene of the game, with a first picture that takes 2.87 seconds. It does not start the game:

    test_cutscene_start.exe <gta_sa.exe>

## Licence

GNU General Public License, version 3, see [LICENSE](LICENSE). GTA San Andreas belongs to Rockstar Games, and the other mods belong to their authors. This project has no connection to them.
