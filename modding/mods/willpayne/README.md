# WILL PAYNE

> **Now a WRAMX plugin:** `wramx/scripting/willpayne.sma` has the same rules
> with every setting a `wp_*` cvar (`wp_status` in the console), plus a kill
> cam, slowed sound/music in bullet time and a wider view in the dive. This C
> version stays as an example of a native WRML mod (`extras/willpayne_c/` in
> the package); don't install both.

Bullet time, shootdodge, dodges and painkillers for Will Rock. Needs the WRML
loader. Everything is tunable in `mods/willpayne.ini`.

## Controls (defaults)

| key | action |
|---|---|
| **Q** | Bullet Time on / off |
| **LALT** + direction | Shootdodge (dive) that way; no direction = forward |
| **V** + direction | Dodge: hop left / right / back (no direction = back) |
| **X** + direction | Roll (no direction = forward) |
| **H** | Use a painkiller |

"Direction" is whatever movement keys you have bound in the game's controls.

## The five ways to move sideways

| | what | time | protection |
|---|---|---|---|
| **Strafe** | vanilla walking | — | — |
| **Dodge** | short hop, 0.25 s | normal | damage ×0.7 |
| **Roll** | low, eases out, 0.55 s | normal | damage ×0.5 |
| **Shootdodge** | dive until you land (0.35–1.25 s), then 0.4 s recovery | world at 30 %, **free** — the meter isn't used | damage ×0.4 and a 35 % chance a hit misses; the current weapon is reloaded at the start |
| **Bullet Time** | toggle | world at 30 %, you at 85 % of real speed, drains 10/s | — |

## Bullet time loop

The meter replaces armor in the bottom-left HUD (the armor counter shows it,
gold while it's running; the armor icon still steps up with the level).

* Starts at 50 of 100 on a new game; needs 10 to switch on.
* Drains 10 per real second while on — a full meter is ten seconds.
* Every kill you make adds 12. Kills within 3 s of the previous one chain:
  12, 18, 24, 30, 36 (capped at ×3). "x3  Bullet Time +24" pops up on chains.
* Armor pickups fill the meter instead (a 25 armor shard = +25).
* Fight → kill → meter → bullet time → more kills.

While time is slowed, enemies, their projectiles, particles and physics run on
the slow world clock. Your movement, mouse look, camera, firing, weapon
cooldowns and weapon animation run on the player clock. A light sepia tint
marks it (`screen_tint`, 0 to turn off).

## Painkillers

Medkits become painkillers: picking one up adds one to your stock (max 8)
instead of healing; with 8 carried the medkit stays on the floor. **H** uses
one: +35 health over one second, never above 100. Small health vials (< 11)
and mega health (≥ 150) keep their vanilla effect (both switchable). The count
is shown in the HUD's key slot, which vanilla keeps hidden, with the health
icon until you supply your own (`painkiller_icon`).

## Saves

Meter and painkillers are stored next to each save as `<save>.wrml` and
restored on load. A save without one (made before installing) loads with the
new-game values. Bullet time is always off after a load.

## Adding your art

* `[hud] meter_icon=` / `painkiller_icon=` — texture names, loaded with the
  game's texture manager.
* Put new or replacement files under `mods/override/` using the game's own
  relative paths (e.g. to re-skin the medkit model and texture as a
  painkiller bottle); the loader serves them instead of the originals.

## How it works

| feature | game side |
|---|---|
| slow world / fast player | loader time director: engine scale `005F72A0`; `gsElapsedTime` swapped during `plrPLAYER::ProcessFRAME` and the player's weapon `ProcessFRAME` (cooldown `wpnWEAPON`+0x15F) |
| dives, dodges, rolls | physics velocity `plrPLAYER_COMMON`+0x2F7, set before physics each frame. The control velocity at +0x353 is rewritten every frame by `ControlFirstPerson`, so it can't carry an impulse. Ground friction (200 u/s² at `0041E786`) is added back during rolls. On the ground = air time (+0x32B) < 0.05 s |
| reload on dive | `pwpWEAPON::Recharge` (`00415250`): clip (+0x18F) += min(clip size (+0x18B) − clip, total ammo (+0x17F) − clip) |
| kills | `aiNPC::StartDeath`, source id `dmgDAMAGE`+0x0C vs player id +0x8C |
| hit reduction / evade | player damage event (types other than 4, which the game treats as armour-piercing) |
| painkillers | `PickHealth` bands from `plrPLAYER_COMMON::PickHealth`: < 11 small, ≥ 150 mega |
| meter in the HUD | for the duration of the HUD update, armor (+0x2A7) holds the rounded meter, so the game draws number, icon and flash itself; restored afterwards. Flash kept for gains only |
| painkillers in the HUD | `key_bar` (HUD +0x6C): un-hidden after the update, text through the game's `uiRENDER_ELEM::SetTextW` |

## Verified vs. needs a playtest

| verified in the real exe under test (`make test`) | needs a playtest with the game data |
|---|---|
| every hook site and all engine calls used | on-screen position and size of the key slot |
| key reading from the game's keyboard buffer | feel/tuning of speeds, hop heights, durations |
| bullet time toggling, drain, player/world clock split, restore | that the ground test (air time) matches every surface |
| player weapons tick on the player clock, NPC weapons don't | the view-model animation speed in bullet time (if some of it runs off the scene clock it will look slow) |
| shootdodge velocity, hop, free slow-mo, reload 3/12 → 12/12 | dodges near walls and ledges |
| kill credit, combos, no double credit | projectile-owner ids for every weapon (rockets etc.) |
| medkit → painkiller, full stock refusal, heal over time | sound: the game's audio isn't slowed |
| evade cancels a hit, damage object left intact | |
| sidecar save/load round trip | |
