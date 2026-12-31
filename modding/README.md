# WRML — Will Rock Mod Loader

A mod loader for the retail **Will Rock** executable (the build this project
reconstructs: `WillRock.exe`, TimeDateStamp `3E563825`, SHA-1
`d5e58236d8c65a1a4e4db2e785cd8c1bae648a34`), plus two mods built on it:

| mod | what it does |
|---|---|
| `powerup_toggle` | Powerups can be switched **off** again, keep their remaining time, and the hourglass slow-motion survives a save/load. |
| `willpayne` | **WILL PAYNE**: bullet time with a kill-fed meter, shootdodge, dodge, roll, and painkillers instead of medkits. Now a WRAMX plugin (`wramx/scripting/willpayne.sma`, every setting a `wp_*` cvar); the original C mod is kept in `extras/willpayne_c/` as a native-mod example. See [`mods/willpayne/README.md`](mods/willpayne/README.md). |
| `wramx` | **WRAMX**: AMX Mod X-style Pawn scripting. Write plugins (`.sma`) in the included editor, **WR Studio**, and the game loads them — with hot reload, cvars, console commands, menus and timers. Ships with plugins for a kill menu, crosshairs, minigun scope, multi-jump, recoil, weapon tweaks, enemy control, sound replacement, a new enemy (the screaming kamikaze), music control, animation control, GoldSrc movement, TimeShift (slow/stop/fast/rewind), a new weapon slot (Zeus' Hand), a grappling hook, an in-game HUD editor, view/HUD/unarmed tweaks, a spawn menu, WILL PAYNE and a level debugger (F10 in game, F11 in WR Studio live, F12 in the level editor). See [`wramx/SCRIPTING.md`](wramx/SCRIPTING.md). |

The loader also adds an **in-game console** (the **`** key) with commands,
cvars and key binds, used by all of the above, and proper widescreen: Hor+ field of view, menus pillarboxed to 4:3, the HUD at the screen's edges, and black instead of the "hall of mirrors" where no geometry is drawn (`wrml.ini`: `widescreen`, `ui_widescreen`, `clear_void`, `fov`).

Nothing in the game folder is modified. Delete `dinput.dll` and the game is vanilla again.

## Install

Copy the contents of `build/game/` next to `WillRock.exe`:

```
WillRock.exe
dinput.dll            <- the loader
wrml.ini
mods/
  powerup_toggle.dll  powerup_toggle.ini
  wramx.dll           <- the Pawn plugin runtime
  override/           <- optional replacement data files (see below)
  sounds/             <- new or replacement sounds, <name>.wav (Zeus' Hand's are here)
wramx/
  SCRIPTING.md        <- the plugin guide
  configs/  plugins/  scripting/ (WRStudio.exe, wrxcc.exe, includes, sources)
```

Updating from an older package: **delete `mods/willpayne.dll`** — WILL PAYNE
is now the `willpayne.wrx` plugin, and both would run at once.

Run the game normally. `wrml.log` next to the exe says what loaded. If the exe
is not the supported build, the loader logs that, installs nothing, and just
passes DirectInput through.

## How it attaches

`WillRock.exe` imports exactly one function from `DINPUT.dll`
(`DirectInputCreateW`). `dinput.dll` is not a KnownDLL, so Windows loads the
copy in the game folder first, before the game's entry point runs. The proxy
forwards every DirectInput export to the real system library (or to another
wrapper named by `chain=` in `wrml.ini`).

In `DllMain` the loader only does memory work: it checks the PE header and 32
bytes at the entry point, then installs its core hooks. Mods are loaded later,
on the game's first `DirectInputCreateW` call (no loader lock).

The image has no relocations, so every address is fixed. All of them come from
one table, `tools/gen_addr.py`, which checks each entry against the exe and
the `.map` (vtable slot contents, call targets, prologue bytes, symbol names)
before it writes `wrml/include/wr_addr.h`. At runtime every patch checks the
bytes it replaces again and refuses on a mismatch.

### Core hooks

| where | how | used for |
|---|---|---|
| `plrPLAYER::ProcessFRAME` | vtable `005D06A8`[34] | frame events, input sampling, player clock, time director |
| `plrPLAYER::ProcessInput` | call at `0041B748` | input event after movement + physics |
| `plrPLAYER::UpdateTimers` | call at `0041B94B` | keeps powerup timers on the world clock |
| `plrPLAYER::ActivatePowerup` (keys) | calls at `0041D385` `0041D3F2` `0041D445` | powerup key event |
| `aiNPC::StartDeath` | call at `0044AC99` (from `aiNPC_WR::StartDeath`) | NPC death event, once per death |
| `plrPLAYER::ProcessCDT_FIREABLE` | vtable [49] | player damage event |
| `plrPLAYER::PickHealth` / `PickArmor` | vtable [54] / [55] | pickup events |
| `plrPLAYER::SetDefaultValues` | vtable [62] | new game / inventory reset event |
| `wrUIHUD_WINDOW::ProcessUpdate` | vtable `005DA3C0`[17] | HUD events |
| `pwp*::ProcessFRAME` (11 weapon classes) | vtable [35] | player weapons tick on the player clock |
| `gslSL::Save` / `Load` | calls at `0051A6D7` / `0051A6E7` | save/load events + sidecar files |
| `fioFILE_DISK::Init`, `fioFILE_MEM::Init`, `fioIsExist` | inline detours | data overrides (only when override files exist) |
| `plrPLAYER::ProcessINIT_LEVEL` | vtable [33] | level start event |
| `uiUI_SYSTEM::Render` | `wrUI_SYSTEM` vtable `005D8B88`[2] | 2D drawing event, console overlay |
| `ShootNotify` | call at `0041B7D6` | weapon fire event |
| `inpINPUT::GetInput` | inline detour `004A6B10` | blocking game input (console, menus) |
| `msgSYSTEM::SendMsg` | inline detour `004BE930` | message event (damage to anything) |
| `sncCHANNEL::Play` | inline detour `004A2390` | sound event |
| `fnmFindDisc` in `snmMANAGER::Add` | call at `004A8255` | sound remapping and `mods/sounds` |
| game window procedure | subclass of the main `HWND` | console keyboard input |

### The time director

The engine has one time-scale float (`005F72A0`, written by
`gsMsgSetElapsedTimeScale`); `gsElapsedTime` is that scale times the real
frame time. The hourglass powerup sets 0.25, the menu saves it and forces 1.0,
death and level start reset it. The director arbitrates between those and any
number of mods:

* world scale = min(what vanilla wants, every mod request);
* it writes only while some mod is asking, plus one write back when the last
  request ends — with no requests the game's own logic is untouched;
* while the world is slowed for a mod, the **player** can run on a faster
  clock: during `plrPLAYER::ProcessFRAME` (movement, mouse look, camera,
  firing, weapon animation) and the player's weapon ticks, `gsElapsedTime` is
  swapped for `realDt × playerScale`, then restored. `UpdateTimers` is given
  the world clock back, because it converts to real time itself.

This is what lets bullet time slow enemies and their projectiles while the
player still aims and moves at close to normal speed.

### Data overrides (for textures and models)

The game loads its data as loose files through `fioFILE_DISK::Init` (textures:
`txmTEXTURE::ReadResample → pctRead → fioFILE_DISK::Init`). Put a file under
`mods/override/` with the same relative path as the game file and it is used
instead. Extra override folders can be listed with `overrides=` in
`wrml.ini`. Only reads are redirected; the index is built once at start.

## Build and test

Requirements: `i686-w64-mingw32-gcc`/`g++`, Python 3 with `pefile` and
`capstone`, and `wine` for the integration test. Pawn 4 (compiler + VM),
Scintilla and Lexilla are vendored in `../third_party`.

```
make            # build/game/ : dinput.dll, mods/*.dll, ini files, wramx/ tree
make test       # all test layers below
```

1. **Address table** — `tools/gen_addr.py` re-verifies all 50 patch sites,
   24 globals and 45 functions against the exe and map.
2. **Rules** — `tests/test_logic.c`, native: the time director and every
   WILL PAYNE rule (105 checks).
3. **Integration** — `tests/run_selftest.sh` runs the real `WillRock.exe`
   under wine with a test build of the loader. The core hooks go into the real
   image exactly as in play, then `WinMain` is redirected into a test driver.
   Game globals are pointed at fake objects laid out with the reconstructed
   offsets, and the tests go through the patched vtables and call sites into
   the game's own code: `ActivatePowerup`, `UpdateTimers`, `Recharge`,
   `gsINP_SYSTEM::IsOn`, `aiNPC::StartDeath`, `uiRENDER_ELEM::SetTextW`,
   `fioIsExist`, `fioFILE_DISK::Init`, the console, binds, entity walking
   through the real `entFindNext`, damage through the real `SendMsg`, and
   the whole WRAMX runtime with real compiled plugins: loading, cvars and
   config files, commands, tasks, menus, forwards, natives, hot reload,
   run-time error line numbers (157 checks).
4. **Pawn dialect** — `tests/pawn/run_dialect.sh` checks the WRAMX compiler
   patches (unpacked strings, `any` tag, array initialisers) in a plain VM;
   `tests/pawn/run_wincompile.sh` checks that the Windows `wrxcc.exe` (under
   wine) builds every bundled plugin identically to the Linux build, from LF
   and CRLF sources.
5. **Docs** — `tests/docs/check_snippets.py` compiles every code block in
   `SCRIPTING.md`.

What the tests cannot cover is the full game with its data: HUD placement,
feel, and interactions with systems that were faked. See the "verified vs.
needs a playtest" table in the Will Payne README.

## Writing a mod

See [`docs/SDK.md`](docs/SDK.md). Short version:

```c
#include "wrml.h"
#include "wr_addr.h"

static const WRML_API *api;

static int on_kill(int ev, void *args, void *user)
{
    WRML_DeathArgs *a = args;
    if (a->killedByPlayer) api->ShowMessage(L"Got one", 1.0f);
    return 0;
}

WRML_EXPORT int __cdecl wrmlModInit(const WRML_API *a, WRML_MODINFO *info)
{
    api = a;
    strcpy(info->name, "Hello");
    api->Subscribe(WRML_EV_NPC_DEATH, on_kill, NULL);
    return 1;
}
```
