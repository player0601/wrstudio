# WR Studio, WRAMX and WRML

Write your own mods for **Will Rock** (Saber Interactive, 2003) as small scripts, in the style of AMX Mod X for Half-Life.

- **WR Studio**: the editor. Write a plugin, press F8, and it runs in the game
- **WRAMX**: runs the plugins inside the game
- **WRML**: the mod loader, with an in-game console, widescreen and replaced files

You need your own copy of Will Rock. No game files are included.

![WR Studio](modding/wramx/wrstudio.png)

## Install

1. Download the zip from [Releases](../../releases).
2. Copy everything inside `install` next to `WillRock.exe`. Keep a copy of `dinput.dll` and `wrml.ini` if you already have them.
3. The files are for **Will Rock 1.2**. For the February 2003 or 1.0 version, then copy the matching folder from `versions` over them.
4. Start the game once. `wrml.log` next to the exe says whether your version was recognised.

To uninstall, delete `dinput.dll`.

## Your first plugin

1. Open `wramx\scripting\WRStudio.exe`.
2. **File > New from template**, pick one.
3. Press **F8**. A running game loads it straight away.

To share it, press **F9**: WR Studio makes a standalone mod that players just copy into their game (Will Rock 1.2).

The guide: [SCRIPTING.md](modding/wramx/SCRIPTING.md). Native C mods: [SDK.md](modding/docs/SDK.md).

## What plugins can do

- Player, weapons, enemies, items, damage, movement
- Menus, HUD, sounds, music, effects, console commands and settings
- Models, entities and trigger boxes of your own
- On 1.2: level scripts, doors, cutscenes, boss bars, and a hook on nearly any function of the game by its name

The last group needs 1.2. The February 2003 and 1.0 files are older and do not have it.

## Folders

| folder | what is in it |
|---|---|
| `modding/studio` | WR Studio |
| `modding/wramx` | the plugin runtime, its include files and guides |
| `modding/wrml` | the mod loader |
| `modding/mods` | two small native mods as examples |
| `third_party/pawn` | the Pawn compiler and runtime, with changes |

## Building

Windows, MSYS2 with 32-bit GCC in `C:\msys64\mingw32`.

- `modding\wramx\build_1.2.ps1` builds `wramx.dll` for 1.2.
- `modding\studio\build.ps1` builds `WRStudio.exe`. First unpack [Scintilla](https://www.scintilla.org/) 5.5.2 into
  `modding\studio\third_party\scintilla552` and Lexilla 5.5.4 into `modding\studio\third_party\lexilla554`.
- The `Makefile` builds the loader and the February 2003 version; see [modding/README.md](modding/README.md).
  Do not use a file built for one version of the game with another.

## Known limits

- In multiplayer, plugins stay off unless one asks for it, and then only for the host.
- Some antivirus programs warn about a `dinput.dll` beside a game. That is how the loader starts.

What changed: [CHANGELOG.md](CHANGELOG.md).

## Legal

[MIT licence](LICENSE) for WR Studio, WRAMX and WRML. Pawn, Scintilla and Lexilla have their own, in
`modding/wramx/licenses`. Will Rock is (c) Saber Interactive / Ubisoft; this is a fan project, not affiliated with or
endorsed by either.