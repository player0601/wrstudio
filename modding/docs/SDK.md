# WRML SDK

Headers: `wrml/include/wrml.h` (the API) and `wrml/include/wr_addr.h`
(generated addresses, offsets and constants). A mod is a 32-bit DLL in
`mods/` exporting

```c
WRML_EXPORT int __cdecl wrmlModInit(const WRML_API *api, WRML_MODINFO *info);
```

Return 1 to stay loaded. The API only grows at the end of `WRML_API`: check
`api->version >= 2` (or `api->size`) before using a v2 function, so a mod
built against v1 still loads. Prefer a Pawn plugin (see
[`../wramx/SCRIPTING.md`](../wramx/SCRIPTING.md)) unless you need raw hooks —
WRAMX itself is a WRML mod (`mods/wramx.dll`) built on the API below. Mods load
in file-name order and all callbacks run on the game thread.

Build with MinGW-w64 (see the `Makefile`), MSVC or clang-cl — the API is
plain C with fixed-width types and `__cdecl` function pointers.

## Events

`api->Subscribe(event, handler, user)`; a handler is
`int handler(int event, void *args, void *user)` and returns 0.

| event | args | when | you can |
|---|---|---|---|
| `WRML_EV_PLAYER_FRAME_PRE` | `WRML_FrameArgs` | before `plrPLAYER::ProcessFRAME` | read input, set velocities, make time requests |
| `WRML_EV_PLAYER_FRAME_POST` | `WRML_FrameArgs` | after it | react to the frame, screen tint |
| `WRML_EV_PLAYER_INPUT_POST` | `WRML_FrameArgs` | after `ProcessInput` (movement, physics, powerup keys done) | |
| `WRML_EV_HUD_PRE` / `_POST` | `WRML_HudArgs` | around `wrUIHUD_WINDOW::ProcessUpdate` | feed the HUD, restyle elements |
| `WRML_EV_NPC_DEATH` | `WRML_DeathArgs` | once per NPC death (`aiNPC::StartDeath`) | `killedByPlayer` compares the damage source id with the player's |
| `WRML_EV_PLAYER_DAMAGE` | `WRML_DamageArgs` | before damage is applied | scale `*amount`, or `cancel = 1` (the damage object is restored afterwards) |
| `WRML_EV_PICK_HEALTH` / `_ARMOR` | `WRML_PickArgs` | health / armor pickup | `handled = 1`, `result` 1 = consumed, 0 = item stays |
| `WRML_EV_PLAYER_RESET` | `WRML_PlayerArgs` | `SetDefaultValues`: new game, inventory reset | reset your own state |
| `WRML_EV_POWERUP_KEY` | `WRML_PowerupArgs` | a powerup key (0 Quad Damage, 1 Unholy Armor, 2 Hourglass) | `handled = 1` to replace `ActivatePowerup` |
| `WRML_EV_SAVE` / `_LOAD` | `WRML_SaveArgs` | after a successful save / load | `SidecarPut` / `SidecarGet` |

| `WRML_EV_RENDER_2D` *(v2)* | `WRML_RenderArgs` | every rendered frame, after the game UI, before the crosshair | `DrawText`, `DrawImage` (only here) |
| `WRML_EV_WEAPON_FIRE` *(v2)* | `WRML_WeaponArgs` | once per shot (`ShootNotify` call site `0041B7D6`) | `suppressKick = 1` skips the camera kick |
| `WRML_EV_MESSAGE` *(v2)* | `WRML_MsgArgs` | every `msgSYSTEM::SendMsg` (damage is id `0x4C5`, data = `dmgDAMAGE`) | edit the data, `cancel = 1` |
| `WRML_EV_SOUND_PLAY` *(v2)* | `WRML_SoundArgs` | a sound channel is about to start (`sncCHANNEL::Play`) | `cancel = 1` |
| `WRML_EV_PLAYER_JUMP` / `_LAND` *(v2)* | `WRML_PlayerArgs` | the vanilla jump started / ended on the ground | |
| `WRML_EV_LEVEL_START` *(v2)* | `WRML_PlayerArgs` | `plrPLAYER::ProcessINIT_LEVEL` | |
| `WRML_EV_MUSIC` *(v2)* | `WRML_MusicArgs` | the game switches music (`_sndSYSTEM::SetMusic`) | `cancel = 1` keeps the current music |
| `WRML_EV_WEAPON_SHOOT` *(v2)* | `WRML_ShotArgs` | `pwp*::ProcessSHOOT` (vtable slot 38): the attack really happens | `cancel = 1` skips the weapon's own attack; `origin`/`dir` come from the weapon's tip (`GetOrgDirTip`) towards the aim point `Shoot` (slot 27) received — the shot message differs per weapon and is not read |

All events fire in single player only.

## Console, commands, cvars (v2)

The loader adds a console to the game (toggle with **`**, `console_key=` in
`wrml.ini`; it pauses the world unless `console_pause=0`).

```c
static void cmd_hello(int argc, const char **argv, const char *args, void *user)
{
    api->ConPrint("hello %s", argc > 1 ? argv[1] : "world");
}
api->RegisterCommand("hello", cmd_hello, NULL, "hello [name]");
int cv = api->CvarRegister("my_speed", "1.5", 0, "how fast");
float f = api->CvarGetFloat(cv);
api->ExecCommand("bind F9 \"hello there; echo done\"");
```

Binds live in `mods/wrml_binds.cfg` and are loaded before any mod, so
`bind_default` never overwrites a player's choice. `BlockGameInput(token,
WRML_BLOCK_NUMBERS)` or `WRML_BLOCK_ALL` stops the game from seeing number keys (menus) or
all input; `ConsoleIsOpen()` tells you when to stay quiet.

## Drawing, sound, entities (v2)

| call | does |
|---|---|
| `DrawText(x, y, argb, L"text", flags, scale, font)` | `uiFONT::PrintW` with the game's fonts (`0` small, `1` big, `2` huge); flags `WRML_TEXT_CENTER/RIGHT` |
| `DrawImage(tex, x, y, w, h, argb)` | a textured quad through `rendDRIVER::RenderQuad`; `tex` from `LoadTexture` |
| `ScreenSize(&w, &h)`, `TextWidth(text, scale, font)` | pixels |
| `PlaySound(name, pos, volumeDb)` | a game sound or `mods/sounds/<name>.wav`; `pos` NULL = on the player |
| `RemapSound(from, to)` | redirects the name lookup in `snmMANAGER::Add` (applies when a sound is next loaded) |
| `EntNext(prev)`, `EntIsValid`, `EntClassName`, `EntTag` | walks the message system's entity list (`entFindNext`) |
| `DamageEntity(ent, amount, type, byPlayer)` | sends the game's damage message (`0x4C5`), so deaths, drops and kill stats behave normally |
| `EntGetPos`, `EntSetPos` | |
| `SpawnProjectile(Ex)(cls, tpl, origin, dir, speed, damage, byPlayer[, spin, linger])` | `entCreate` with a `pjlPJL_INIT` like `pwpBASOOKA::ProcessSHOOT`; the class keeps its own model (it looks up parts such as `BULLET` by name); `tpl` is a separate model riding on the hidden projectile |
| `ModelCreate/Move/Remove/Attach`, `EntSetHidden` | free-standing template instances (`gsLVL_SYSTEM::FindTplName` loads on demand, `scnSCENE::CreateInst`); moved by rewriting `animINST+0x60` + `Invalidate(0xC4)` like `SetDir_XZ`; hidden via `animINST+4` bit 0 |
| `SpawnEntity(cls, tpl, origin, dir)` | the level loader's path (`entCreate(class, inst, NULL, 0)`): no init block, no level-file properties |
| `EntGetDir`, `EntSetDir`, `CameraOrigin` | |
| `MusicPlay/Stop/Current/Volume/Lock` | `sndSYSTEM` (`0x612018`) vtable +0x48/+0x4C/+0x50/+0x5C with our own `sndMUSIC` records; `mods\music\` via the `fnmFindDisc` call in `SetMusic` (`004AAEFE`); `WRML_EV_MUSIC` from a hook on `_sndSYSTEM` vtable slot 18 |
| `RegisterClass(name, base, tpl)`, `ClassExists` | copies a class record (`0x940C30`, 0x90 bytes each) through `entRegisterClass` right after `wrAPP_SYSTEM::InitSubsys` (vtable `005DAD08` slot 2) |
| `AnimCount/Name/Find/Get/Set/Release` | `animINST` +0xE0 sequence, +0x24 time, +0x138 template (+0x8C count, +0x90 0x88-byte records, name first); `SetAnimSeq` `004C4E50`, `FindSeqName` `004C2D30` |
| `EntSound(ent, name, mode, volumeDb)`, `EntSoundStop`, `EntSoundPlaying` | an `sncCHANNEL_SPH` built like `aiMINO::ProcessINIT`'s and registered with `gsSND_SYSTEM::AddChannel(chn, ent, NULL)` (the entity's TERM deletes it; it is only touched while it is still in the entity's channel list). Mode 1 = descriptor flag `0x40000` (`sncCHANNEL::Play` carries on instead of restarting — the `mino_appear` mechanism), 2 = `0x40002` (loop) |
| `DomKinds/DomKind/DomCount/DomInfo/DomPoint` | every `gsDOMAIN_LIST`: `gsSysVis`, `gsSysSound+0x28/+0x2C`, `0060F030`/`0060F02C` (message/secret), `aiaArenaDomList`, `aiSpawnDomList`, `domClnList`, `domActList`, `domTptList`, `domKillList`; list +0x9C count, +0xA0 domains; domain +0x94 `scnDOMAIN` (box at +0x18/+0x24, triangles at +0x30), +0xC8 object (+0x18 name), +0xD0 bit 0 player inside |
| `WorldToScreen(pos, &x, &y)`, `DrawLine3D(a, b, argb)` | `camCAMERA::TransformPoint`/`ProjPoint` and `RenderLine`'s viewport mapping; `rendDRIVER::RenderLine` |
| `EngineStat(WRML_STAT_*)`, `LevelName()`, `DebugEvent(i, ...)` | counters, `gsSceneFullName`, the spawn/removal log |
| `PhysSet/PhysGet(WRML_PHYS_*)` | player movement literals rewritten in place (gravity 30 / water 2 at `0041ECA6`/`0041EC8D`, walk 5/30 and run 10/90 in `ProcessInput`, jump 10 at `0041FB9D`, look limits 175/5: the `fcom`/`fcomp` operands at `0041F600`/`0041F621` in `ControlFirstPerson` repointed) |

### Phase 11 (API fields appended at the end of `WRML_API`)

| call | does |
|---|---|
| `NpcKill(npc, gib)` | damage message first; if the enemy is still standing, its own `StartDeath` (vtable slot 35) |
| `PlayerRevive(health)` | clears `moveflags` bits 2 (dead) and 0x10000 (gibbed), health, velocity, and the death camera blend (`plrCAM_CTRL` +0x3C/+0x40) |
| `SoundPitch/SoundGetPitch`, `EntSoundPitch(ent, p)` | `IDirectSoundBuffer::SetFrequency` from the buffer's own rate (`_sndBUFFER` +8 WAVEFORMATEX); the buffers are created with `DSBCAPS_CTRLFREQUENCY` (the caps literal at `004A994D`, `sound_pitch=0` in `wrml.ini` leaves it alone), and both buffer vtables' `Play` (slot 12) pass through a hook that applies it |
| `SoundRescan()` | new files in `mods\sounds` invalidate the matching `snmMANAGER` entry (`snmSOUND_DATA::Invalidate` `004A7D60`), also checked every 1.5 s |
| `MusicRate/MusicGetRate`, `MusicGetVolume` | `IMediaSeeking::SetRate` (sndSYSTEM +0x165E); volume clamped to DirectShow's 0 .. -100 dB |
| `ViewFov/ViewGetFov`, `ViewWidescreen/ViewIsWidescreen`, `ViewMapFov(deg, cinematic)` | the five `camCAMERA::SetAngleHor` calls (zoom, unzoom, zoom blend, the window's 75, cutscenes) and the window's `SetAspectRatioHW(0.75)` redirected: Hor+ in tangent space from `gssScreenDX` |
| `HudSet(name, what, value)`, `HudTexture`, `HudVisible`, `HudText`, `HudIcon`, `HudPulse` | `uiELEMENT::FindChildElement` from `wrUI_SYSTEM`+0x12C; flags +4 (0x2000 hidden), `uiRENDER_INFO` at +0x6C (`SetColor/SetColorText/SetTex/SetAlpha`), the icon bar's `uiRENDER_ELEM*` at +0x118 (`SetTextW`, icon +0xF4, text colour +0xA8), pulse +0x128 |
| `PainColors(normal, shield)`, `DamageFlash(argb, secs)`, `ShowPain(argb, secs)` | the `push` immediates in `plrPLAYER::ProcessCDT_FIREABLE` (`0041BDD8`, `0041BDEB`, `0041BE15`, `0041BE1C`); `wrUIHUD_UH_WINDOW::ShowPain` (`wrUI_SYSTEM`+0x144) |
| `WeaponHide/WeaponHidden`, `WeaponTake(i)` | `animINST`+4 bit 0 on the current weapon's model, each frame, restored on a switch; owned flag and ammo cleared |
| `TimeRecord(s)`, `TimeRewind(on, speed)`, `TimeRecorded`, `TimeRewinding` | a 20 Hz ring of enemies/projectiles (and the player) — position, facing, health, animation — played back with the world stopped |
| `Trace(from, to, skip, &hit, &ent)` | `scnSCENE::ShootRay` (`004CF890`) with an `entCDT_REFINE_EXCL` (`005CF368`) like the bullet weapons build: `cdtINFO` +4 instance (+0x13C entity), +0x10 point, +0x1C distance |
| `AimEnt(&point)` | what `plrPLAYER::UpdateCursor` found this frame: `0x9483A8` entity, `0x94838C` point |

New `wrml.ini` keys: `widescreen=1`, `fov=75`, `sound_pitch=1`.

### Phase 12

| call | does |
|---|---|
| `UiWidescreen(mode)` | menus pillarboxed: the UI camera's view window becomes the centred 4:3 rect (`uiUI_SYSTEM::_Resize` call sites), every 2D UI polygon is squeezed into it in `d3dREND_DRIVER::DrawPoly` (vtable `005DB708` slot 16, only when called from `RenderPolyCompat` — the return address), the mouse mapped back (`uiUCoord2SCoord` call in `wrUI_SYSTEM::Update`); in game the element being drawn (`uiELEMENT::ProcessAction(2)`, detoured, keeps a stack) is anchored by its design box: left third, right third, centre, or stretched when page-wide |
| `ClearVoid(on)` | `gsRENDER_SYSTEM::SwapBuffers` clears z only for the next frame (`or ecx, 2` at `0050652D`): 3 adds the colour buffer |
| `UiRefresh/UiInfo`, `RttiName(obj)` | the element tree from `wrUI_SYSTEM+0x12C` (+0x10 next, +0x14 child, +0x18 name, +0x58 box); class names from the map's 774 vtables (`WR_VTABLE_NAMES`, generated), the game itself has no RTTI |
| `HudMove/HudMoveReset/HudScreenBox` | per-element design-space offset and scale applied in the same DrawPoly hook |
| `MpMode/MpNextPlayer` | `gsMP_SYSTEM+0x28`; `GetNextPlayer` (`004FBDA0`) |

Also fixed: `plrCAM_CTRL::ZoomNotify` saved the camera's (mapped) FOV and
restored it through the mapping again — its two calls (`0041D08F`,
`0041D171`) are wrapped to save the asked FOV; FOV/aspect requests for the
UI camera (`uiSystem+0x110`, which is `gsCameraPtr` in menus) pass through
untouched; sound buffers get their rate set on every play (1.0 =
`DSBFREQUENCY_ORIGINAL`), and a pitch change re-tunes the buffers played in
the last 5 s; mod model instances get `gsLVL_SYSTEM::InstLoadNotify` /
`InstDestroyNotify` (vtable +0x2C / +0x34) like `entRegister` gives entities.

New `wrml.ini` keys: `ui_widescreen=2`, `clear_void=1`. Console: `ui_widescreen`, `clear_void`, `ui_tree`.
New WRAMX forward: `wr_hud_update()` (from `WRML_EV_HUD_POST`).

## Time

```c
int tok = api->NewTimeToken();
api->RequestWorldScale(tok, 0.3f);   /* world at 30 %; >= 1 releases       */
api->RequestPlayerScale(tok, 0.85f); /* player at 85 % of real time        */
api->RealDt();                       /* wall-clock seconds this frame      */
```

World scales go from 0 (stopped; the engine keeps a floor of 0.0005 because
it divides by it) to 8; the player scale is the player's clock as a fraction
of real time (0 = with the world, up to 4). Requests are combined (a
slow-down wins over a speed-up, then the slowest; max player) with every other mod and with
the vanilla hourglass. Make your request every frame from
`PLAYER_FRAME_PRE`; the scale is applied at the end of the frame, so the next
`gsElapsedTime` is computed with it. Release on death — the game resets the
scale to 1.0 then anyway.

## Input

`KeyDown / KeyPressed / KeyReleased(dik)` use DirectInput scan codes, read
from the game's own keyboard buffer (`_inpINPUT` +0x188C, filled by
`GetDeviceState`), sampled once per player frame. Codes 256–260 are mouse
buttons 1–5. `ParseKey("LALT")` turns an ini string into a code.

`ActionOn(C_ACT_FORWARD)` reads the game's bound actions (the same table
`gsINP_SYSTEM::IsOn` reads), so it follows the player's key bindings.
`GameplayActive()` is true in single player, in a level, with no menu,
cutscene or demo, and the player alive and not frozen.

## Game helpers

| call | does |
|---|---|
| `Player()` | `plrPLAYER*` or NULL |
| `ShowMessage(L"text", secs)` | `wrUI_SYSTEM::ShowMsgW`, the game's centre message |
| `LoadTexture("name_4x4")` | `txmMANAGER::Add(name, 0, -1)` |
| `ScreenTint(0xAARRGGBB)` | one frame of `gsRENDER_SYSTEM::SetColorFullScr` |
| `IniInt / IniFloat / IniString(ini, section, key, ...)` | reads `mods/<ini>`; ints accept `0x...` |
| `SidecarPut / SidecarGet(key, data, len)` | per-save blobs (≤ 1 KB each), stored in `<save>.wrml` |

Fields: `WR_F32 / WR_I32 / WR_U32 / WR_PTR(ptr, OFS_...)` with the offsets in
`wr_addr.h` (health `0xCC`, armor `0x2A7`, powerups `0x2C7`, velocity
`0x2F7`, weapons `0x23F` / `0x243`, clip `0x18F`, ...). Game methods are
`__thiscall`: declare pointers with `WR_THISCALL`.

## Raw hooks

For anything the events don't cover. Each checks the site and refuses on a
mismatch (logged to `wrml.log`).

```c
api->HookVTable(vtbl, slot, expectedFn, myFn, &orig);
api->RedirectCall(callSite, expectedTarget, myFn);   /* an E8 rel32 call */
api->Patch(addr, expectBytes, newBytes, len);
api->Detour(addr, expectBytes, stealLen, relocMask, myFn, &trampoline);
```

A vtable slot or call site the loader already hooks is no longer "expected"
for another mod — use the event instead. For `Detour`, generate the arguments:

```
$ python3 tools/hookgen.py plrPLAYER_COMMON::IsActivePowerup T
#define T_ADDR  0x00425CC0u
#define T_STEAL 5
#define T_RELOC 0x00000000u
static const uint8_t T_BYTES[5] = {0x8B, 0x54, 0x24, 0x04, 0x56};
```

`hookgen` disassembles the prologue, picks whole instructions, marks `E8/E9`
rel32 instructions for relocation, and refuses short or conditional branches
in the stolen bytes and any jump into the middle of the patch.

## Adding an address

Add it to the tables in `tools/gen_addr.py` with the map name or the bytes it
must match, run it, and use the generated name. If it doesn't verify, the
header isn't written.

## Finding things

`tools/wrdis.py <addr|Class::Method>` (in the reconstruction's `tools/`)
disassembles a function with map names and decodes float immediates — the
values Ghidra loses on `__fastcall` float arguments. `tools/q.py vt <Class>`
lists a vtable with slot owners.

## The live link (level debugger)

With the cvar `dbg_live 1` WRML writes `<game>\wrml_live.txt` every
`dbg_live_rate` seconds (default 0.25; written to a temp file and renamed),
and runs every line of `<game>\wrml_cmd.txt` as a console command (the file
is renamed away first, so a tool can append to it at any time). WR Studio's
Level Debugger and the level editor use it. The snapshot is line-based:

```
WRML_LIVE 1
seq <n>
time <seconds>
level <file>
fps <fps> frame_ms <ms> timescale <scale>
player <x> <y> <z> vel <x> <y> <z> health <h> armor <a> weapon <i> flags <hex> floor <dy>
facing <x> <y> <z>
camera <x> <y> <z> dir <x> <y> <z> fov <deg>
stats entities <n> channels <n> models <n> classes <n>
music <track>
inside <domain>, <domain>...
domlist <kind> <key> <count> <label>
dom <kind> <index> <inside 0|1> <minx> <miny> <minz> <maxx> <maxy> <maxz> <name>
ent <id> <class> <x> <y> <z> <health|-1> <0 other|1 enemy|2 dead enemy>
event <+|-> <age> <class> <x> <y> <z>
con <console line>
end
```

Commands for tools: `dbg_tp x y z`, `dbg_tp_dom <kind> <i>|<name>`,
`dbg_where`, `dbg_domains [kind]`, `dbg_ents [class]` (WRML), and
`dbg_spawn`, `dbg_spawn_at`, `dbg_overlay_toggle`, `dbg_mark` (the
`level_debugger` plugin).

### Phase 13

| call | does |
|---|---|
| `TraceEx(from, to, skip, &hit, &ent, &normal)` | `ShootRay`, then `scnSCENE::GetCDTFace` (`004CCB10`) for the face's normal |
| `EatWheel(on)` | the wheel's virtual keys (`0x130`/`0x131` in the input's key array) are zeroed after `GetInput`; `MWHEELUP`/`MWHEELDOWN` (codes 261/262) read them, one press per notch |
| `LayerPlay/Stop/Volume/GetVolume/Playing/Rate`, `MusicFade` | four DirectShow graphs of our own (`CLSID_FilterGraph`, `RenderFile`, `IBasicAudio` for the volume, `IMediaSeeking` to loop and for speed); files found like the game's music (`sndSYSTEM+0x14` folder, `mods\music` first); fades in dB, per frame |

WRAMX: `wr_get_damage_source` resolves `dmgDAMAGE+0x0C` (the source's entity id) against the player and the entity list.
