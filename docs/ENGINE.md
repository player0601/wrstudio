# The Will Rock engine at run time

This is the companion to two other documents:

* `SABER3D_ENGINE.md` (the level editor's) covers the **data**: the file
  formats, the property-sheet keys, the classes a level can place, how
  multiplayer is configured;
* `docs/ARCHITECTURE.md` (this project's) covers the **code layout**: the
  layers, the subsystem prefixes, the class hierarchy.

This one covers **how the running game works**: what happens in a frame,
who owns what, which globals and offsets matter, how the subsystems talk to
each other, and where the mod loader (WRML) and the scripting runtime
(WRAMX) plug in. Everything here was read from the binary and its linker map
and, where marked *tested*, exercised inside the real `WillRock.exe` by the
loader's self-test. Addresses are for the build this project targets.

---

## 1. What the engine is

**Will Rock** (Saber Interactive, published by Ubisoft, June 2003) runs on
Saber Interactive's own C++ engine. The studio was founded in 2001; Will
Rock was its first game. Saber's engine was later named **Saber3D**. It
first shipped under that name in **TimeShift** (2007), and later versions
powered the new graphics of *Halo: Combat Evolved Anniversary* (2011),
running alongside Bungie's original game engine. Some histories say Saber3D
was written *after* Will Rock, others call Will Rock's engine its first
version. The code here has the same naming, layering and data formats that
the community knows from later Saber3D tooling, so it is best read as
**the first generation of Saber3D**. It is not a licensed engine: there is
no Unreal, Lithtech or id code in it.

| | |
|---|---|
| language / compiler | C++, Microsoft Visual C++ 6-era (MSVC name mangling, `__thiscall`) |
| platform | 32-bit Windows; image base `0x00400000` |
| graphics | Direct3D through DirectDraw (`DirectDrawCreateEx`, DirectX 7-style interfaces, built with the DirectX 8 SDK -- `dxerr8`), wrapped by `d3dDRIVER` / `d3dREND_DRIVER`; the engine can transform and project itself (a software path) and uses hardware T&L when the card has it |
| audio | DirectSound buffers (`_sndBUFFER`) for effects, DirectShow for music (`_sndSYSTEM`) |
| input | DirectInput (exclusive keyboard and mouse) through `inpINPUT` |
| network | DirectPlay 8 (`netDRV_DPUBI`); Ubi.com online through a bundled GameSpy SDK |
| scripting | none in code: behaviour is data-driven through **property sheets** (`psSHEET`, `[SECTION] key = value`) inside templates and levels |
| RTTI | none for game classes (only the bundled libraries have it): an object's class is known from its vtable address and the map file |

**The build.** `WillRock.exe` with PE timestamp `0x3E563825` (21 Feb 2003).
It is the only build that shipped with a linker `.map` file, and the map
is what made this project possible. The level editor's notes describe it as
a **pre-release beta**: it already contains nearly all of retail 1.0, and
the file formats are the same. Some tuning values differ, and a few fixes
only arrived in retail. One example is the "hall of mirrors" where no
geometry is drawn, which retail 1.0 fixed by clearing the screen. WRML's
`clear_void` does the same here.

---

## 2. Layers

```
  game content  ai_*, pwp_*/plw_*, pjl_*, wrsfx_*, wrsob_*, wr_*, plr_*   (Will Rock itself)
  gs / gs_shared  the game shell: level, entities glue, UI, sound, input, save/load, MP, domains
  engine          scene, animation, objects, collision, particles, shaders, textures, file IO, property sheets
  drv             Direct3D, DirectInput, video modes, network transport
  m3d / ap        math (with MMX/3DNow!/SSE paths, chosen at run time by m3dSimdType), memory, config, logging
```

The prefixes are the namespaces: `ent` entities, `msg` messages, `anim`
animation, `obj` geometry, `scn` scene, `cdt` collision, `cam` cameras,
`rend`/`d3d` rendering, `ui`/`gss` interface, `snd`/`snc`/`snm` sound,
`inp` input, `ai` enemies, `pwp` player weapons, `pjl` projectiles, `dmg`
damage, `dom` domains (trigger volumes), `cin` cinematics, `ps` property
sheets, `txm` textures. See `ARCHITECTURE.md` for the full table and counts.

---

## 3. The global objects

Almost every subsystem is a single object reached through a global pointer.
These are the ones a mod touches. The full list is in
`modding/wrml/include/wr_addr.h`, and every entry is checked against the
binary when the project builds.

| global | address | what |
|---|---|---|
| `plrPlayer` | `006035F8` | the player (`plrPLAYER*`) |
| `gsScenePtr` | `0094821C` | the loaded scene (`scnSCENE*`): geometry, instances, collision |
| `gsCameraPtr` | `00948228` | the camera being drawn with. **In menus this is the UI's own camera** |
| `gsSysLevel` | `0094824C` | level system: `FindTplName` loads templates on demand; `InstLoadNotify` registers instances |
| `msgSystem` | `008B6720` | the message system (an object, not a pointer); its address list is the entity list |
| `gsElapsedTime` | `009482DC` | this frame's seconds of **world** time (scale x real, clamped to 0.1) |
| time scale | `005F72A0` | the world clock's scale (the Hourglass powerup sets 0.25) |
| `gsAppState` | `00948224` | flags: `0x40000` in a level, `0x1000` a menu is up, `0x20000` MP client, `0x800`/`0x400` demo play/record |
| `uiSystem` | `0094DCE8` | `wrUI_SYSTEM`: the UI tree, its camera, the HUD |
| `gsSysSound` / `sndSystem` / `snmManager` | `00948230` / `00612018` / `00612038` | 3D sound / DirectSound + DirectShow / the sound cache |
| `gsSysInput` | `00948238` | input: devices, the action table |
| `rendDrv` | `009344EC` | the renderer (`d3dREND_DRIVER`) |
| `gsSysMP` | `00948250` | multiplayer state; `+0x28` is the mode (0 none, 1 single, 2 host, 3 client, 4 dedicated) |
| `txmManager` | `00611FD8` | textures by name |

---

## 4. A frame

```
WinMain  ->  the app loop  ->  window "acts"
  act 0   gssWND_RENDER: camera aspect 0.75 and FOV 75 (when the window is set up)
          ... each frame:
  input   inpINPUT::GetInput (DirectInput state, actions)
  logic   msgSystem dispatches the frame to every entity:
          plrPLAYER::ProcessFRAME  ->  ProcessInput, ControlFirstPerson,
                                       ProcessPhysics, weapons, UpdateTimers
          aiNPC::ProcessFRAME / Think, projectiles, effects, doors ...
  act 7   the scene: gsRENDER_SYSTEM renders gsScenePtr through gsCameraPtr
          the UI: uiUI_SYSTEM::Render (vtable slot 2) -- menus and HUD
          the crosshair: gscCURSOR::Draw
  swap    gsRENDER_SYSTEM::SwapBuffers: present, then clear for the next frame
```

**Time.** Every entity reads `gsElapsedTime`, which is the real frame time
times the time scale, clamped to 0.1 s. There is no separate player clock in
the engine. WRML's time director adds one: it changes the scale and swaps
`gsElapsedTime` around the player's frame, so slow motion can leave the
player fast, and a stopped world can still let the player move. The engine
divides by the scale in places (the real-time clock in
`plrPLAYER::UpdateTimers`), so the scale never reaches 0. Its floor is
0.0005. At that floor a projectile still creeps (1/2000 of its speed), so
while the world is stopped WRML also skips `physMATH::ProcessPhysics`
(vtable slot 6 of `physMATH` and `physDRIFT_MATH`: every projectile, chunk
and piece of debris) -- no move, no collision.

Not everything runs on `gsElapsedTime`. **`gsTime`** is `timeGetTime()`,
real milliseconds, and the sound channels run on it (below). The SP
player's **body** is a separate entity: `plrPLAYER +0x377` is a
`plrPLAYER_MP` (template `player_mp`), the model shadows, mirrors and a
third-person camera show. Its own `ProcessFRAME` runs in the world's loop
and advances its animation with `gsElapsedTime`, so WRML swaps the clock
for it as it does for the player.

**Where WRML runs.** The player's `ProcessFRAME` (vtable slot 34) is the
heartbeat. Before it run plugin frames, input sampling, binds and time
requests. After it run models riding on projectiles, animation holds,
sound, music layers, the view, and the rewind recorder. Drawing for mods
happens after the game's UI render (vtable slot 2). The console is drawn
last.

---

## 5. Entities and messages

**Entities.** Everything that lives in a level is an `entENTITY` (the
player, enemies, projectiles, doors, items, effects).

* Its `+0xBC` is its `animINST`, the model instance. `animINST+0x13C`
  points back to the entity.
* `+0x14` is a four-letter type tag: `$NPC`, `PLYR`, `$ITM`, `$DST`,
  `$SFX`.
* `+0x8C` is its id, which damage and messages use to name it.
* `+0xCC` is its health.

**Classes.** Classes are registered by name at boot with `entRegisterClass`
into a table at `00940C30` (0x90 bytes per entry: name, tag, type, factory,
template). A level instance (an "SNIA" in the editor's terms) names a
template, and the template's `[ANIM_PROP] nameClass` names the class.
`entCreate(scene, class, template, createData, init)` builds one.
`entRegister` then calls the level's `InstLoadNotify` on its model, which
prepares its textures, materials, shader and shadow. A model created without
that notify only draws if the level happens to have loaded the same template
already. That was the cause of the thrown shovel that "sometimes" showed.

**Messages.** The engine is message-driven. `msgSYSTEM::SendMsg(target, id,
data, sender)` delivers a message, and each class's `ProcessMsg` / `Process*`
methods handle it. The ones that matter:

| id | what |
|---|---|
| `0x4C5` | damage: a `dmgDAMAGE` (+4 type, +8 amount, +0xC source entity id); the player's `ProcessCDT_FIREABLE`, an NPC's `ProcessCDT` |
| `0x4C6` | a shot: weapons send it to themselves (`ProcessSHOOT`) after `Shoot` succeeded -- also how the server tells clients |
| `0x3EC` | to the level system when the UI activates (the menu's state) |
| frame / init / term | the per-frame and lifetime calls every entity gets |

**Damage types** (`dmgDAMAGE+4`): 0 weapon, 1 general, 2 explosion,
3 reduced (x0.3 on NPCs), 4 kill (ignores armour). Only `dmgWEAPON` /
`dmgGENERAL` / `dmgDAMAGE` exist as classes. *What* hit you is the **source
id**: the projectile (`sfx_bsk_bullet`, `pjl_stone1_cyclop`...), the enemy
itself for melee, or the player for their own splash. WRAMX resolves it in
`wr_get_damage_source()`.

**Single player is a local server.** Single player and multiplayer share one
code path. Single player is a server with one client: entities declare
themselves syncable, and saves (`.wrs`) are recordings of the same sync
records the server sends (see the editor's `WRS.md`).

---

## 6. The player

`plrPLAYER` (and `plrPLAYER_COMMON` / `_MP` in multiplayer):

| offset | what |
|---|---|
| `+0x23F` / `+0x243` | weapons array (11 `pwpWEAPON*`) / current index |
| `+0x24B` | view pitch, 90 = level; `ControlFirstPerson` refuses to turn past 175 / below 5 (`fcom` at `0041F600` / `0041F621`) |
| `+0x29B` | move flags: 2 dead, 4 god, 0x100 jumping, 0x200 crouched, 0x400 no gravity, 0x800 under water, 0x10000 gibbed, 0x200000 frozen, 0x20000000 zoomed |
| `+0x2A7` | armour |
| `+0x2C7` | powerups (3 x {state, time}) |
| `+0x2F7` | the physics velocity |
| `+0x373` | `plrCAM_CTRL`: zoom (state, target, saved FOV), death camera blend (+0x3C/+0x40) |

**Movement is kinematic.** `ProcessInput` writes a walk/run velocity from the
keys every frame (5 / 10 units per second, accelerations 30 / 90). The
**physics velocity** (`+0x2F7`) is separate: it carries knockback, jumps and
falls, and is damped on the ground by 200 per second. Gravity is 30, or 2
under water. The jump is 10 units per second. These are literals in the code,
so WRML's `PhysSet` rewrites them where they are used. GoldSrc movement turns
the kinematic part off and drives the physics velocity itself. **Scale:** run
speed 10 = Half-Life's 320, so 1 unit is about 32 Half-Life units.

**Zoom.** `plrCAM_CTRL::ZoomNotify` saves the camera's current FOV and aims
55 degrees below it. `Update` blends between the two, and `ZoomClear` puts
the saved one back. Any mod that rewrites the FOV has to account for that
saved value, because it reads the camera's own field. WRML's widescreen did
not at first, and every crossbow zoom widened the view.

---

## 7. Weapons, projectiles, damage

Each player weapon (`pwp*`, 11 slots) has the same virtual shape:

* `ProcessFRAME`: the weapon's own frame.
* `Shoot(target, aimPoint)`: checks ammo and cooldown, traces or spawns,
  then sends `0x4C6`.
* `ProcessSHOOT(msg)`: the attack happens: the hit message, the effects.

Hitscan weapons trace with `scnSCENE::ShootRay` through an
`entCDT_REFINE_EXCL` that skips the shooter, with a range of 200. The
bazooka, acid gun and crossbow create a projectile with `entCREATE` and a
`pjlPJL_INIT` block (two velocities, damage, owner id). The projectile looks
up named parts in its own model (`BULLET`, `rot_center`) and crashes if a
part is missing. That is why WRML spawns projectiles with their class's own
template, and carries a different model riding on top. Explosions go
through `dmgDispatchExplosDamage` with radius falloff.

---

## 8. Enemies

`aiNPC` (95 virtual slots) and `aiNPC_WR`, then one family per enemy
(`aiMINO`, `aiCYCLOP`, `aiAMUR_GENERIC`...).

* `+0x53F` holds the AI flags: `0x200000` dead, `0x800000` frozen (the Medusa
  gun's state, which also stops the animation).
* `StartDeath` is virtual slot 35.

Behaviour is a goal/state machine (`Think`, `SelectGoal`,
`EvalAnimGoalSeq`). Attacks are tied to animation through
`animINST::IsActionFrame`: an arrow leaves on a tagged frame. Each class
builds an `animSYSTEM` transition table in `SetupAniSystem` and reads its
tuning from its template's property sheet in `ProcessINIT`. Paths come from
`cgm` navigation meshes. Domains (`dom_ai`, `dom_arena`) spawn enemies and
gate arenas.

---

## 9. Collision and rays

The level's static geometry is a voxel grid (`cdtCOLL_SCN`). Moving models
have bounding volumes (`abvBVOL`) and per-face tests.

`scnSCENE::ShootRay(from, dir, dist, flags, refine, info)` is the one ray
everything uses: hitscan weapons, the crosshair (`plrPLAYER::UpdateCursor`
fills a global `cdtINFO` every frame), AI line of sight and floor placement.
It takes a `cdtREFINE`, which filters instances:

* instances flagged 1 or 0x10 at `animINST+4` are skipped;
* flag 2 skips the level's geometry, 8 skips models;
* `+8` is one instance to skip.

The result `cdtINFO` holds:

* `+4` the instance that was hit (0 for the level);
* `+0x10` the point;
* `+0x1C` the distance.

`GetCDTFace` gives the face and its normal. WRML exposes this as
`wr_trace_line` / `wr_trace_normal`, and the GoldSrc movement's surfing and
edge friction are built on it.

**Rigid bodies.** `rgdRIGID` (class `rigid`) and `phys` are rigid bodies. A
rigid body builds its hull from an object of its model whose name marks it
as a hull (`objIsNFace`). Without one it has no shape.

---

## 10. Rendering and the camera

**The camera.** `camCAMERA` fields:

| offset | what |
|---|---|
| `+0x14C` / `+0x150` | horizontal / vertical FOV |
| `+0x154` | aspect, height/width |
| `+0x80` | projection distance |
| `+0x8C..+0x138` | the viewport rectangle in projection space |
| `+0x13C..+0x148` | the view window in pixels |
| `+0x158` / `+0x15C` | pixels per unit |

A point on screen is `(proj - viewport origin) * pixelsPerUnit + window
origin`. `SetAngleHor` rebuilds the viewport from the FOV and aspect.

**The game's own aspect.** The game sets aspect 0.75 and FOV 75 whatever the
resolution, so widescreen comes out stretched. WRML's `widescreen` gives the
world camera the real aspect and a Hor+ FOV. In tests on a 16:9 screen, the
game's 75 becomes 91.3. Cutscenes are kept in frame.

**The renderer.** `d3dREND_DRIVER`, vtable `005DB708`. Scenes go through
`BeginCamera` (projection and view matrices), objects through `RenderObj`,
and screen-space polygons through `DrawPoly` (slot 16; 2D quads, and nothing
off-screen). `RenderPolyCompat` / `RenderQuad` build those quads for the UI
and the crosshair. `SwapBuffers` presents the frame and then clears only the
z buffer (`or ecx, 2` at `0050652D`), which leaves the hall of mirrors.

---

## 11. The interface (ui.tpl)

The whole interface is **one 3D model**: `ui.tpl`, loaded as a scene
instance and drawn through its own camera (`ui_camera`, a viewport of
`(0,0,1,1)`, not a FOV).

* **Elements.** Its objects become `uiELEMENT`s by their `[UI_PROP] type`
  (`wr_btn`, `wr_hud_wnd`, `wrh_iconbar`...). The tree starts at
  `wrUI_SYSTEM+0x12C`. Each element has:
  * `+0x10` next sibling, `+0x14` first child;
  * `+0x18` name;
  * `+4` flags (0x2000 hidden);
  * `+0x58` its box on the **design page**;
  * `+0x6C` its render info, `+0x118` its text/icon element.
* **Layout.** The design page is the `ui_top` object's size (`+0xEC/+0xF0`)
  and is stretched to the screen (`+0xFC/+0x100` scale). Text and pictures
  are drawn at design position times scale; 3D parts go through the UI
  camera. The mouse maps to the page with `uiUCoord2SCoord`.
* **Menus.** `uiUI_SYSTEM::Activate` swaps `gsCameraPtr` to the UI camera,
  saving the game's camera at `+0x114`, and sets `gsAppState |= 0x1000`. A
  mod that changes "the camera" in a menu changes the menu.
* **The HUD.** `hud_wnd` holds:
  * `wrh_iconbar`s: `health_bar`, `armor_bar`, `ammo_bar`, `money_bar`,
    `key_bar`, `boss_bar`, `powerup01..03`;
  * the air meter (`underwater`);
  * the messages (`hud_messages`);
  * the pain overlay `hud_uh_wnd`/`blood_pic`. Its picture is **white** and
    is tinted at show time (red, or blue with the Unholy Shield):
    `wrUIHUD_UH_WINDOW::ShowPain`, called from `ProcessCDT_FIREABLE`.

  `wrUIHUD_WINDOW::ProcessUpdate` refreshes the HUD each frame, rewriting a
  counter only when its value changed.

`modding/wramx/UI_ELEMENTS.md` lists every element name. `ui_tree` in the
console prints the live tree.

---

## 12. Sound and music

**Effects.** Every sound name is resolved by `snmMANAGER::Add`
(`fnmFindDisc(dir, name, "wav")`) into a cache entry (400 slots). An entry
is unloaded after 15 s unused. A sound plays on a channel
(`sncCHANNEL::Play`, descriptor flags: 2 loop, `0x40000` keep going) into a
DirectSound buffer (`_sndBUFFER`: `+0x42` the `IDirectSoundBuffer`, `+8` its
format). The game creates buffers without `CTRLFREQUENCY`. WRML adds it so
that pitch can change, and sets every buffer's rate when it plays. Before
that fix, a buffer kept a slowed rate on its next play. Enemies own channels
registered on themselves (the minotaur's roar), and those die with them.

**A channel's clock.** `sncCHANNEL` times its sound itself:
`AdvanceTime(ms, &playing)` (vtable slot 9) adds `gsTime`'s step to
`+0x5C`, takes it modulo the sample's length (`snmSOUND_DATA +0x178`, ms)
into `+0x64`, and `ValidatePlay` then stops the buffer once the clock is
past the end -- or, if the buffer stopped first, plays it again from
`+0x64`. A buffer played at another frequency breaks that: slowed, it is
cut off when the clock runs out; sped up, it is restarted over and over
until the clock catches up. WRML runs the clock at the buffer's real
frequency (`GetFrequency` over the sample rate).

**Changing the music's rate** (`IMediaSeeking::SetRate`) flushes and
re-seeks the graph: tens of milliseconds, on the calling thread. WRML makes
the call from a worker thread.

**Music.** One DirectShow graph inside `_sndSYSTEM`. `SetMusic(record,
fade)` with a fade only stores the record; `UpdateMusic` switches two
seconds later.

| offset in `_sndSYSTEM` | what |
|---|---|
| `+0x118` | volume in dB, 0 to -100 |
| `+0x165A` | `IMediaControl` |
| `+0x165E` | `IMediaSeeking` (speed) |
| `+0x166A` | `IBasicAudio` |

Levels switch between soft, hard and fight music through music domains.
WRML adds four more graphs of its own ("music layers") so that tracks can
play in step and crossfade.

---

## 13. Levels, templates and data

A level (`.lg`) holds:

* the scene's geometry, collision and textures;
* lights;
* domains: trigger volumes for visibility, sound, music, messages, secrets,
  actions, AI, arenas, cleanup, kill and teleport;
* **SNIA** instances (template + class + matrix + property sheet) and
  **LPTA** actors (templates embedded in the level).

Templates (`.tpl`) are models with animation, a property sheet and their
textures (`.pct`, often DXT). `gsLVL_SYSTEM::FindTplName` loads a template
on demand by name, which is why mods can spawn things a level never placed.

Loose files can replace packed ones: the engine opens everything through
`fioFILE_DISK::Init` / `fioFILE_MEM::Init` / `fioIsExist`, and WRML's
`mods/override` detours those three functions.

---

## 14. Multiplayer

There are four modes: single, deathmatch, co-op and treasure hunt. The
transport is DirectPlay 8. The server is authoritative and replicates
entities with sync records; one-off events are pushed with
`SendMP_Server_2_ClientAll`. A dedicated server exists (`-dedicated`).
`gsMP_SYSTEM::GetNextPlayer` walks the players. WRML and WRAMX run their
gameplay hooks in single player only (`gsSysMP+0x28 == 1`).

---

## 15. Quirks worth knowing

* The world clock is clamped to 0.1 s per frame, and the time scale must
  never be 0.
* The game's classes have no RTTI. A class name comes from its vtable
  address; WRML ships the map's 774 vtables for `RttiName`.
* In menus, `gsCameraPtr` is the UI camera.
* The crossbow zoom saves the camera's FOV and restores it later.
* An instance created outside `entRegister` needs `InstLoadNotify`, or it
  may not draw.
* Collision queries hand every instance to a refine filter that reads
  `animINST+0x13C`. A free-standing model must be flagged `0x10`, or the
  player touching it crashes (GPF `0042253E`).
* A projectile class needs its own model's named parts, or it crashes
  (GPF `004BBFAE`).
* Sound buffers are reused per sound, so per-play state such as rate must be
  set on every play.
* Sound channels time their sounds in real milliseconds (`gsTime`), not in
  game time: a pitched buffer needs its channel's clock scaled too.
* `IMediaSeeking::SetRate` blocks while the graph flushes; don't call it
  every frame.
* Will Rock's world is y-up and right-handed: looking down +z, +x is on your
  **left**.

---

## 16. Where mods plug in

| what | how (WRML) |
|---|---|
| frame, player physics, input | player vtable slot 34 (`ProcessFRAME`), `ProcessInput` / `UpdateTimers` call sites, `inpINPUT::GetInput` detour |
| damage, death, pickups | `ProcessCDT_FIREABLE` slot 49, the `aiNPC::StartDeath` call site, `PickHealth/Armor/Powerup` slots 54-56, the `0x4C5` message detour |
| weapons | every weapon's `ProcessFRAME` / `ProcessSHOOT` / `Shoot` slots |
| time | the time-scale setter and the player's clock swap |
| sound | `sncCHANNEL::Play` detour, the `fnmFindDisc` call in `snmMANAGER::Add`, buffer `Play` slots, the buffer caps literal |
| music | `_sndSYSTEM` slot 18 (`SetMusic`) and the music lookup call |
| view | the five `SetAngleHor` calls, the window's aspect call, the two `ZoomNotify` calls, the pitch literals |
| UI | `uiUI_SYSTEM::Render` slot 2, `wrUIHUD_WINDOW::ProcessUpdate` slot 17, `uiELEMENT::ProcessAction` detour, `DrawPoly` slot 16 (optional widescreen UI) |
| classes | `wrAPP_SYSTEM::InitSubsys` slot 2 (new classes after the game's) |
| files | the three file-open functions |

Every one of these sites is listed in `wr_addr.h` with the bytes it expects.
The loader checks them before patching and logs and skips any that do not
match. The scripting guide (`modding/wramx/SCRIPTING.md`) shows what each
one makes possible from a plugin.

---

*Sources: the binary and its map (this project); the level editor's
`SABER3D_ENGINE.md` (formats, classes, multiplayer, boot order); Saber
Interactive's history from Wikipedia.*
