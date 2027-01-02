# WRAMX — Pawn scripting for Will Rock

WRAMX is to Will Rock what AMX Mod X is to Half-Life: you write a plugin in
**Pawn** (`.sma`), compile it to a `.wrx`, drop it in `wramx/plugins`, and the
game runs it. Plugins get forwards (events) and natives (functions) for the
player, weapons, enemies, the HUD, sounds, menus, console commands, cvars and
timers. Saving a new `.wrx` while the game runs reloads it on the spot.

![WR Studio](wrstudio.png)

---

## Contents

1. [Folder layout](#1-folder-layout)
2. [Your first plugin](#2-your-first-plugin)
3. [WR Studio and the command-line compiler](#3-wr-studio-and-the-command-line-compiler)
4. [The in-game console](#4-the-in-game-console)
5. [Pawn in 5 minutes (and how it differs from AMX Mod X)](#5-pawn-in-5-minutes)
6. [Forwards](#6-forwards)
7. [Natives](#7-natives)
8. [Recipes](#8-recipes)
9. [Example plugins](#9-example-plugins)
10. [Config files](#10-config-files)
11. [Troubleshooting](#11-troubleshooting)
12. [What is tested and what needs a playtest](#12-what-is-tested-and-what-needs-a-playtest)
13. [AMX Mod X: what carries over](#13-amx-mod-x-what-carries-over)
14. [Plugins working together: APIs and forwards](#14-plugins-working-together-apis-and-forwards)
15. [New for Will Rock 1.2](#15-new-for-will-rock-12)

---

## 1. Folder layout

```
WillRock.exe
dinput.dll                  the mod loader (WRML)
wrml.ini
mods/
  wramx.dll                 the Pawn runtime
  wrml_binds.cfg            key binds (written by the game)
  sounds/                   your .wav files (play them by name)
  override/                 replacement game data files (textures, models...)
wramx/
  SCRIPTING.md              this file
  configs/
    plugins.ini             which plugins load, in order
    wramx.cfg               every plugin cvar (generated, then yours to edit)
    core.ini                runtime settings (hot reload)
    sound_rules.cfg         used by the Sound Pack plugin
  plugins/                  compiled plugins (*.wrx)
  scripting/
    WRStudio.exe            the editor
    wrxcc.exe               the compiler
    compile.bat             compiles every .sma here into ../plugins
    include/                wramx.inc and friends
    *.sma                   plugin sources
```

## 2. Your first plugin

Open `wramx/scripting/WRStudio.exe`, **File → New from template → Console
command + cvar**, or type this:

```pawn
#include <wramx>

new g_pAmount;

public plugin_init()
{
    register_plugin("Heal", "1.0", "me");
    g_pAmount = register_cvar("heal_amount", "25", FCVAR_ARCHIVE, 0.0, "health per heal");
    register_concmd("heal", "cmd_heal", -1, "heal [amount]");
    wr_bind_default("H", "heal");
}

public cmd_heal(id)
{
    new Float:amount = read_argc() > 1 ? read_argv_float(1) : get_pcvar_float(g_pAmount);
    wr_set_health(wr_get_health() + amount);
    client_print(id, print_center, "+%.0f health", amount);
    return PLUGIN_HANDLED;
}
```

Save it as `heal.sma` and press **F8** (Compile & Install). WR Studio compiles
it into `wramx/plugins/heal.wrx` and adds `heal.wrx` to `plugins.ini`. If the
game is running, the plugin loads right away. In game, press **H** or open the
console with **`** and type `heal 50`.

## 3. WR Studio and the command-line compiler

### WR Studio

| key | action |
|---|---|
| F7 | Compile (to `wramx/plugins` when the game folder is known, else next to the source) |
| F8 | Compile & Install: also adds the plugin to `plugins.ini` |
| F1 | Look up the word under the cursor in the function list |
| Ctrl+Space | Complete a function / constant name (the list also pops up by itself after 3 letters) |
| Ctrl+F / Ctrl+H / F3 | Find / Replace / Find next |
| Ctrl+G | Go to line |
| Ctrl+/ | Comment or uncomment the selection |
| Ctrl+N / O / S / W | New / Open / Save / Close tab |
| F5 | Start the game |
| Shift+F5 | Start the game in a level you choose |
| F9 | Make a standalone mod (see below) |
| F10 | The game's own C++ source (Will Rock 1.2); there: F12 definition, Ctrl+F all files, F9 put a hook for the function into your plugin |
| F11 | Level Debugger: the running game, live |

* The panel on the left lists every native, forward, constant and stock from
  the include files, with its documentation. Type to filter; double-click to
  insert.
* Typing `(` after a function name shows its parameters; hovering a name shows
  its signature.
* Errors and warnings appear at the bottom; double-click one to jump to the
  line (it is also marked in the margin).
* **Tools → Game folder** sets where Will Rock is. When WR Studio runs from
  `<game>\wramx\scripting` it finds the game by itself.
* **Tools → Edit plugins.ini / wramx.cfg** opens the config files.
* View menu: dark/light theme, font size.
* **Tools → Level debugger (F11)** watches the running game
  (`wrstudio_debugger.png` shows it). It turns the
  game's `dbg_live` on and reads the snapshot WRML writes to
  `<game>\wrml_live.txt` four times a second:
  * a tree with the engine (level, fps, frame time, time scale, entity /
    sound-channel / model / class counts, music), the player (position,
    velocity, facing, health, armor, weapon, move flags, the domains he is
    in), the camera, **every domain of every kind** (visibility, sound,
    music, message, secret, action, enemy spawn, arena, cleanup, kill,
    teleport) with its box, every entity by class, the spawn log and the
    last console lines. It updates in place, so what you open stays open.
  * a top-down map around the player: domain boxes in the level editor's
    colours (white = he is in it), enemies (red, grey when dead), other
    entities (blue), the player and his facing. Wheel zooms, drag pans,
    double-click follows him again, right-click teleports him there or
    spawns the class in the box at that spot.
  * double-click a domain or an entity in the tree to teleport there; type
    any console command at the bottom (it reaches the game through
    `<game>\wrml_cmd.txt`); **In-game overlay** toggles the F10 overlay.

### A standalone mod

**Build → Make a standalone mod (F9)** turns plugins into a mod that players
just copy into their game: no `wramx` folder, no console, no `plugins.ini`.

1. Open your `.sma` and press F9.
2. Give it a name and pick the plugins that belong to it.
3. Check the files on the right. The sounds, music, textures and models your
   plugins name are already picked; click a file to add it or leave it out.
4. **Extra folder** (optional): a folder laid out like the game's, with `bin`,
   `database`, `scenes`, `textures`... Everything in it goes with the mod.
5. **Make it**. The mod is in `wramx\standalone\<name>`, with a zip beside it:

```
bin/dinput.dll              the mod loader
bin/mods/<name>.dll         your plugins, compiled, in one file
bin/mods/sounds, override   the mod's files
<name>_readme.txt           how to install, remove and change settings
```

* Settings: the lines of your `wramx.cfg` that belong to the plugins are built
  in. A player can change them in a text file `bin/mods/<name>.cfg`.
* File functions (`write_file`, nvault, json...) use `bin/mods/<name>/` instead
  of `wramx/`.
* Players have no console, so give your commands a key with `wr_bind_default`.
* Several standalone mods work together, also beside a normal WRAMX. A plugin
  that is already running is not loaded a second time.
* Test it in a copy of the game that has no `wramx` folder.
* Your `.sma` is not in the dll, but the compiled code can be taken apart like
  any program. Do not put secrets in it.
* Only ship sounds and models you may share.

### wrxcc (command line)

```
wrxcc heal.sma -o..\plugins\heal.wrx
wrxcc -iC:\my\includes heal.sma          extra include folder
wrxcc -d1 heal.sma                       no line info (smaller .wrx)
```

`wrxcc` is the Pawn 4 compiler with the WRAMX dialect switched on (see §5). It
finds `include\` next to itself. `compile.bat` compiles every `.sma` in the
folder into `..\plugins`, like AMX Mod X's `compile.exe`.

By default the compiler stores line information in the `.wrx` (`-d2`), so a
run-time error tells you the file, line and function.

## 4. The in-game console

Will Rock has no console of its own; the loader adds one.

* **`** (the key under Esc) opens and closes it. The game pauses while it is
  open (`console_pause=0` in `wrml.ini` to keep it running). Another key:
  `console_key=F12` in `wrml.ini`.
* Text size: `con_textscale 0.7` (console) and `wr_menu_scale 1.0` (menus);
  1.0 is the game's HUD text size. Put them in `wramx/configs/wramx.cfg` to keep them.
* Up/Down: history. Mouse wheel or PageUp/PageDown: scroll (Ctrl+Home / Ctrl+End:
  top / bottom). Tab: complete a command or cvar.
* Typing a cvar name shows its value and description; `name value` sets it.

Built-in commands:

| command | |
|---|---|
| `help [filter]` / `cmdlist` | list commands |
| `cvarlist [filter]` | list cvars with values |
| `bind <key> "command"` | bind a key; `unbind <key>`; `bindlist` |
| `bind_default <key> "command"` | bind only if the key is free |
| `exec <file>` | run a config file |
| `echo`, `clear`, `reset <cvar>` | |
| `wr_plugins` | list plugins and their status |
| `wr_reload [plugin]` | reload one plugin, or all |
| `wr_load <file.wrx>` / `wr_unload <plugin>` | load / unload without editing plugins.ini |
| `wr_cvars_save` | write the current cvar values to `wramx.cfg` |
| `wr_version` | |

Binds are saved in `mods/wrml_binds.cfg`. Commands separated by `;` run in
order: `bind F9 "wr_multijump_count 2; echo triple jump on"`.

Key names: `A`–`Z`, `0`–`9`, `F1`–`F12`, `SPACE`, `ENTER`, `TAB`, `ESC`,
`BACKSPACE`, `CAPSLOCK`, `LSHIFT`, `RSHIFT`, `LCTRL`, `RCTRL`, `LALT`, `RALT`,
`UP`, `DOWN`, `LEFT`, `RIGHT`, `INSERT`, `DELETE`, `HOME`, `END`, `PGUP`,
`PGDN`, `NUMPAD0`–`NUMPAD9`, `MOUSE1`–`MOUSE5`, and `MINUS`, `EQUALS`,
`LBRACKET`, `RBRACKET`, `SEMICOLON`, `APOSTROPHE`, `GRAVE`, `BACKSLASH`,
`COMMA`, `PERIOD`, `SLASH`. `console_key` accepts `GRAVE`, `F1`–`F12`,
`INSERT`, `HOME`, `END`, `PAUSE`, `SCROLL`.

## 5. Pawn in 5 minutes

Pawn is a small C-like language with one data type, the 32-bit **cell**.
Tags (`Float:`, `bool:`) tell the compiler how to treat a cell.

```pawn
new count = 3;                     // integer
new Float:speed = 9.5;             // float: note the tag
new bool:on = true;
new name[32] = "minotaur";         // string = array of cells, 0-terminated
new Float:vel[3];                  // array

stock Float:half(Float:x) { return x / 2.0; }   // "stock": unused = not compiled

public my_task(id) { }             // "public": the runtime can call it by name
```

* Mixing tags (`new x = wr_get_health();`) is **warning 213: tag mismatch**.
  Use `new Float:x = ...`, or convert with `floatround()` / `float()`.
* Float literals need a dot: `2.0`, not `2`.
* `sizeof arr` is the array length; `charsmax(arr)` is `sizeof arr - 1`, the
  number of characters that fit.
* Functions are called by name in `set_task`, `register_concmd`,
  `menu_create`: those must be `public`.

### Differences from AMX Mod X

Most AMX Mod X code ports with few changes. The differences:

| AMX Mod X | WRAMX |
|---|---|
| `enum { A, B, C }` for constants | `const { A, B, C };` or `const A = 0;` (Pawn 4 dropped anonymous enums) |
| escape character `^` (`"^n"`) | escape character `\` (`"\n"`, `"\""`) — `^y ^r ^w ^d ^g` in **menu text** are colour codes, not escapes |
| `get_user_health(id)` etc. with player ids | single player: `wr_get_health()`; functions that take an `id` accept any value |
| `client_print(id, print_chat, ...)` | `print_chat` and `print_center` both show a centred message; `print_console` goes to the console |
| `cstrike`, `fakemeta`, `engine` modules | the `wr*` natives in §7 |
| `.amxx`, `amxxpc` | `.wrx`, `wrxcc` |
| `addons/amxmodx/configs/plugins.ini` | `wramx/configs/plugins.ini` |
| `amxx.cfg` / `exec` in `plugin_cfg` | `wramx.cfg` is generated from your `register_cvar` calls and executed before `plugin_cfg` |

Strings are unpacked (one character per cell), as in AMX Mod X; `"..."` and
`{...}` literals are unpacked too (the compiler is patched for that).

## 6. Forwards

Define any of these as `public` and the runtime calls them. All plugins get
every forward, in `plugins.ini` order. Where a return value matters, the
highest value any plugin returns wins.

| forward | when | return |
|---|---|---|
| `plugin_init()` | the plugin loaded: register cvars, commands, menus | |
| `plugin_cfg()` | after every `plugin_init` and after `wramx.cfg` ran: read cvars here | |
| `plugin_end()` | unloaded or reloaded: undo what you changed | |
| `wr_frame(Float:dt)` | every gameplay frame, before the player moves (`dt` = wall-clock seconds; for physics use `wr_frametime()`) | |
| `wr_postframe(Float:dt)` | every gameplay frame, after the player moved and fired | |
| `wr_level_start()` | a level started | |
| `wr_player_reset()` | new game / inventory reset | |
| `wr_player_jump()` | the player jumped (the game's own jump) | |
| `wr_player_land()` | the player landed after a jump | |
| `wr_weapon_fire(weapon)` | once per shot | `PLUGIN_HANDLED`: no camera kick |
| `wr_weapon_shoot(weapon)` | the attack really happens (`ProcessSHOOT`, after `Shoot` succeeded); `wr_get_shot` gives origin and direction | `PLUGIN_HANDLED`: skip the weapon's own attack |
| `wr_player_damage(Float:damage, type)` | the player is about to be hurt | change with `wr_set_damage`; `PLUGIN_HANDLED` ignores the hit |
| `wr_npc_damage(npc, Float:damage, attacker, type)` | an enemy is about to be hurt | same |
| `wr_npc_death(npc, bool:by_player)` | an enemy died | |
| `wr_pickup_health(Float:amount)` | walking over health (< 11 small, ≥ 150 mega) | `PLUGIN_HANDLED`: used up, no effect; `PLUGIN_HANDLED_MAIN`: stays on the floor |
| `wr_pickup_armor(Float:amount)` | walking over armour | same |
| `wr_sound(const name[])` | a sound is about to play | `PLUGIN_HANDLED` silences it |
| `wr_hud_draw()` | every rendered frame — the only place drawing works | |
| `wr_hud_update()` | the game has just updated its HUD and is about to draw it: change HUD elements here (`wr_hud_show`, `wr_hud_text`...) | |
| `wr_powerup_key(index)` | a powerup key was pressed | `PLUGIN_HANDLED` replaces the game's handling |
| `wr_save()` / `wr_load()` | a game is saved / loaded: `wr_data_*` | |
| `wr_music(const name[])` | the game switches music (a level's music area, the menu) | `PLUGIN_HANDLED` keeps the current music |

## 7. Natives

WR Studio's function list has the full documentation of each native (it
reads the include files). This is the overview.

### Plugin, console, cvars, commands — `wramx.inc`

| | |
|---|---|
| `register_plugin(name[], version[], author[])` | |
| `server_print(fmt[], ...)`, `console_print(id, fmt[], ...)` | print to the console |
| `client_print(id, type, fmt[], ...)` | `print_center`, `print_chat`, `print_console`, `print_notify` |
| `log_amx(fmt[], ...)` | write to `wrml.log` |
| `register_cvar(name[], value[], flags, Float:fvalue, description[])` | returns a pointer; saved in `wramx.cfg` |
| `get_pcvar_num/float/string`, `set_pcvar_num/float/string` | by pointer |
| `get_cvar_num/float/string`, `set_cvar_*`, `cvar_exists`, `get_cvar_pointer` | by name |
| `register_concmd(cmd[], function[], flags, info[])` / `register_clcmd` | `public function(id)` |
| `read_argc()`, `read_argv(n, out[], len)`, `read_argv_int(n)`, `read_argv_float(n)`, `read_args(out[], len)` | inside a command |
| `server_cmd(fmt[], ...)`, `server_exec()` | run console commands |
| `wr_bind(key[], cmd[])`, `wr_bind_default(key[], cmd[])` | key binds |
| `set_task(Float:time, func[], id, param[], len, flags[], repeat)` | `"a"` repeat n times, `"b"` forever |
| `remove_task(id)`, `task_exists(id)`, `change_task(id, Float:time)` | |
| `wr_data_set_num/float/str(key[], v)`, `wr_data_get_num/float/str` | stored in the save game |
| `get_gametime()`, `wr_realtime()`, `get_systime()`, `random_num(a, b)`, `random_float(a, b)` | |
| `wr_frametime(which = 0)` | seconds this frame: 0 the player's clock (use it for velocities), 1 the world's, 2 wall clock |
| `get_plugin_name`, `get_plugins_num`, `is_plugin_loaded(name[])` | |

Tasks count gameplay time in real seconds: they stop while the game is paused
or in a menu and are not slowed by slow motion.

### Strings — `wrstring.inc`

`format`, `formatex` (`%d %i %u %x %c %s %f %.2f %b %%`), `strlen`, `copy`,
`add`, `equal`, `equali`, `contain`, `containi`, `str_to_num`,
`str_to_float`, `num_to_str`, `float_to_str`, `strtolower`, `strtoupper`,
`replace`, `replace_all`, `trim`, `strbreak`, `parse(text[], a[], alen, b[], blen, ...)` (words, "quoted" ones kept whole), `isdigit`, `isalpha`,
`isspace`, `isalnum`. Plus Pawn's `float.inc`: `float`, `floatround`,
`floatabs`, `floatsqroot`, `floatsin`, `floatcos`, `floatpower`...

### Menus — `wrmenu.inc` (AMX Mod X "newmenus")

`menu_create(title[], handler[])`, `menu_additem(menu, name[], info[])`,
`menu_display(id, menu, page)`, `menu_cancel`, `menu_destroy`, `menu_items`,
`menu_pages`, `menu_item_getinfo`, `menu_item_setname`, `menu_setprop`
(`MPROP_PERPAGE`, `MPROP_TITLE`, `MPROP_EXIT`, `MPROP_BACKNAME`...),
`player_menu_info`.

Keys: **1–7** items, **8** back, **9** more, **0** exit. While a menu is open
the number keys don't switch weapons. The handler gets `MENU_EXIT` when the
menu is closed. Colours in menu text: `^w` white, `^y` yellow, `^r` red, `^d`
grey, `^g` green.

### Player — `wrplayer.inc`

| | |
|---|---|
| `wr_player()` | the player entity, 0 in menus |
| `wr_get/set_health`, `wr_get/set_armor`, `wr_get/set_money` | floats |
| `wr_get/set/add_velocity(Float:v[3])`, `wr_get/set_origin`, `wr_get_aim_vector` | y is up; the game's jump is 10 units/s |
| `wr_get_player_flags()` | `WR_FL_JUMPING`, `WR_FL_CROUCHING`, `WR_FL_GOD`, `WR_FL_ZOOMED`... |
| `wr_is_alive()`, `wr_is_on_ground()`, `wr_is_jumping()`, `wr_set_godmode`, `wr_get_godmode` | |
| `wr_force_jump(Float:speed = 10.0)` | jump from anywhere |
| `wr_view_punch(Float:pitch, Float:yaw)` | turn the view (recoil) |
| `wr_camera_kick(x, y, z, Float:duration)` | shove the camera like the shotgun |
| `wr_get_powerup(index, &Float:time)`, `wr_set_powerup(index, state, Float:time)` | Quad Damage, Unholy Armor, Hourglass |
| `wr_key_id(name[])`, `wr_key_down/pressed/released(key)` | raw keys; `MWHEELUP` / `MWHEELDOWN` are keys too (every notch a press) |
| `wr_block_wheel(bool:on)` | the wheel stops switching weapons (bind it to something else) |
| `wr_action_down/pressed(action)` | the player's bindings: `WR_ACT_JUMP`, `WR_ACT_ZOOM`, `WR_ACT_FIRE`... |
| `wr_gameplay_active()` | in a level, alive, no menu/console/cutscene |
| `wr_set_timescale(Float:world, Float:player)`, `wr_get_timescale()` | the world's clock, **0** (stopped) to **8** (fast forward); `player` is your own clock as a fraction of real time (0 = run with the world, up to 4) — `wr_set_timescale(0.0, 1.0)` stops the world while you move on |
| `wr_freeze_projectiles(bool:on)`, `wr_world_stopped()` | hold every projectile, chunk and piece of debris where it is (no move, no hit) — a stopped world does it by itself; the player's body (`player_mp`: shadow, mirrors, third person) always runs on the player's clock |
| `wr_force_action(action, on)` | hold a game action down as if its key were held (`WR_ACT_CROUCH`: a forced crouch); 0 lets go, -1 asks; level start lets go |
| `wr_sound_unpitched(const name[], bool:on = true)` | this sound keeps its normal pitch while `wr_sound_pitch` bends the others (bullet-time cues) |
| `wr_time_record(seconds)`, `wr_time_rewind(bool:on, Float:speed)`, `wr_time_recorded()`, `wr_time_rewinding()` | rewinding time: the last `seconds` (≤ 30) of enemies and projectiles (and you, with the cvar `rewind_player 1`) are recorded and played backwards; enemies killed meanwhile come back with `rewind_revive 1` |
| `wr_revive(Float:health = 100.0)` | get up after dying |
| `wr_set_base_fov(Float:deg)`, `wr_get_base_fov()`, `wr_widescreen(bool:on)`, `wr_is_widescreen()` | field of view (what 4:3 shows at the game's 75; zooms keep their ratio) and real-aspect widescreen with Hor+ FOV (on by default, `widescreen=` / `fov=` in `wrml.ini`) |
| `wr_set_physics(prop, Float:v)`, `wr_get_physics(prop)`, `wr_reset_physics()` | the player's movement literals, changed in the game's code: `WR_PHYS_GRAVITY` [30], `_GRAVITY_WATER` [2], `_WALK_SPEED` [5], `_WALK_ACCEL` [30], `_RUN_SPEED` [10], `_RUN_ACCEL` [90], `_JUMP_SPEED` [10], `_PITCH_MAX` [175] / `_PITCH_MIN` [5] (how far you can look down / up, 90 = level), `_GROUND_FRICTION` [200, how fast the physics velocity — knockback, `wr_set_velocity` — dies on the ground]; reset them in `plugin_end`. Note: Will Rock walks kinematically (the walk/run speed is applied directly, not through the physics velocity) |
| `wr_get_camera_origin(Float:o[3])` | the eye position |
| `wr_weapon_anim(seq[], mode, time)`, `wr_weapon_anim_has(seq[])`, `wr_weapon_anim_time(&len)` | play a sequence of the weapon model in your hands (once / loop / pose; `WR_WANIM_OFF` gives it back) |
| `wr_camera_set(origin[3], target[3])`, `wr_camera_release()` | your own camera, every frame until released (also while dead: death cams, orbits) |

### Weapons — `wrweapon.inc`

Weapons are `WR_WPN_SHOVEL`, `COLT`, `SHOTGUN`, `MACHINEGUN`, `CROSSBOW`,
`ACIDGUN`, `BAZOOKA`, `MEDUSA`, `MINIGUN`, `BOMB`, `ATOMICGUN` (0–10).

| | |
|---|---|
| `wr_get_weapon()`, `wr_set_weapon(w, animated)`, `wr_has_weapon`, `wr_give_weapon(w, Float:ammo)` | |
| `wr_get/set_weapon_ammo`, `wr_get/set_weapon_clip`, `wr_get/set_weapon_clipsize`, `wr_reload_weapon` | |
| `wr_get/set_weapon_prop(w, prop, Float:v)` | `WPROP_FIRERATE`, `WPROP_DAMAGE`, `WPROP_MAXAMMO`, `WPROP_COOLDOWN` |
| `wr_get/set_projectile_speed(w, Float:speed)` | bazooka (50), acid gun (128), crossbow (297.6) |
| `wr_set_damage(Float:d)`, `wr_get_damage()` | inside `wr_player_damage` / `wr_npc_damage` |
| `wr_get_damage_source()`, `wr_last_damage_source(&Float:age)` | what hit the player: the projectile (`sfx_bsk_bullet`, `pjl_stone1_cyclop`...), the enemy (melee) or `wr_player()` (your own splash) |
| `wr_get_shot(Float:origin[3], Float:dir[3])` | inside `wr_weapon_shoot`: where the attack starts and points |
| `wr_spawn_projectile(class[], model[], origin[3], dir[3], Float:speed, Float:damage, by_player, Float:spin, Float:linger)` | spawns a projectile the way the bazooka does; `"sfx_bsk_bullet"` is the rocket. The projectile keeps its own model (classes look up named parts in it) and `model` (any template, e.g. `"pwp_svl_item"`) rides on it, tumbling at `spin` rad/s and staying `linger` s where it ended |
| `wr_model_create(template[], origin[3], dir[3])`, `wr_model_move`, `wr_model_remove`, `wr_model_attach(model, ent, spin, linger)`, `wr_model_anim(model, seq[], loop, speed)` | any template as a free-standing model; loaded on demand, gone with the level; `wr_model_anim` plays one of its sequences |
| `wr_hide_weapon(bool:hide)`, `wr_weapon_hidden()` | hide the weapon in your hands (it still works) |
| `wr_take_weapon(w)` | take a weapon away (not owned, no ammo) |

### Enemies and entities — `wrnpc.inc`

Entities are handles, 0 = none. Class names are the level file's names:
`ai_mino`, `ai_cyclop`, `ai_glad_knife`...; a trailing `*` matches a prefix.

| | |
|---|---|
| `find_ent_by_class(start, class[])` | `while ((e = find_ent_by_class(e, "ai_mino*")))` |
| `is_valid_ent`, `wr_ent_classname`, `wr_ent_tag`, `wr_is_npc` | |
| `wr_get/set_ent_health`, `wr_get_ent_maxhealth`, `wr_get/set_ent_origin` | |
| `wr_npc_alive(npc)`, `wr_npc_count(class[])` | |
| `wr_kill_npc(npc, bool:gib)`, `wr_damage_ent(ent, Float:dmg, type, bool:by_player)` | through the game's damage path: death animation, drops, kill stats |
| `wr_npc_freeze(npc, bool:on)`, `wr_npc_frozen` | stops AI and animation, like the Medusa gun |
| `wr_npc_set_speed(npc, Float:rate)`, `wr_npc_get_speed` | 1.0 = normal |
| `wr_npc_set_target(npc, target)`, `wr_npc_get_target` | make enemies fight each other |
| `wr_npc_set_passive(npc, bool:on)`, `wr_npc_is_passive` | stops attacking |
| `wr_spawn_ent(class[], template[], origin[3], dir[3])` | **experimental**: an entity created the way the level loader creates one (no level-file properties such as waypoints); `""` template = the class's own |
| `wr_get_ent_dir`, `wr_set_ent_dir` | facing direction |
| `wr_ent_set_hidden(ent, bool:hidden)` | the engine's own hide flag |
| `wr_register_class(name[], base[], template[] = "")`, `wr_class_exists` | a **new entity class**: a copy of an existing class (same behaviour) under a new name, optionally with its own model; registered right after the game registers its own, so levels and `wr_spawn_ent` can use it. Call it in `plugin_init` |
| `wr_anim_count(ent)`, `wr_anim_name(ent, seq, out[], len)`, `wr_anim_find(ent, name[])` | the model's animation sequences (`"IDLE"`, `"TROT"`... — the part after `_SEQ_`) |
| `wr_anim_get(ent, &Float:time)`, `wr_anim_set(ent, seq, Float:time, bool:hold)`, `wr_anim_release(ent)` | current sequence; switch (`animINST::SetAnimSeq`); `hold` puts it back whenever the AI switches away |
| `wr_spawn_item(template[], origin[3], dir[3])` | spawn by template, the class taken from the template itself, the way the level places items: `"item_medkit1"`, `"item_armor2"`, `"pwp_stg_ammo"`, `"pwp_bsk_item"`, `"item_quad_damage"`... |
| `wr_trace_line(start[3], end[3], Float:hit[3], &ent, skip = -1)` | the game's own ray (`scnSCENE::ShootRay`, as the guns use it) through the level and every model with collision: 1 if something is in the way, where, and which entity (0 = the level). `skip`: an entity it passes through, -1 = you |
| `wr_trace_normal(start[3], end[3], Float:hit[3], Float:normal[3], &ent, skip)` | the same ray, and the normal of the face it hit (slopes, walls, ceilings) |
| `wr_aim_target()`, `wr_aim_point(Float:p[3])` | the entity and the point under the crosshair this frame (the game's own aim ray) |
| `wr_can_see(eye[3], ent)` | stock: nothing between a point and the entity |
| `wr_ent_sound_pitch(ent, Float:pitch)` | the pitch of the entity's own channel (1.0 = normal) |
| `wr_ent_sound(ent, sound[], mode, Float:volume_db)`, `wr_ent_sound_stop(ent)`, `wr_ent_sound_playing(ent)` | a sound on the entity's own channel: it follows the entity and dies with it. `WR_SND_ONCE` (re)starts it; `WR_SND_KEEP` keeps it going without restarting — call it every frame while a state lasts, the way the minotaur's roar runs through its APPEAR animation; `WR_SND_LOOP` loops until stopped |

### Files — `wrfile.inc` (AMX Mod X names)

`file_exists`, `dir_exists`, `mkdir`, `delete_file`, `file_size`,
`read_file(file[], line, text[], len, &txtlen)`, `write_file(file[], text[], line = -1)`,
`fopen`, `fclose`, `fgets`, `fputs`, `fprintf`, `feof`, `get_configsdir`,
`get_datadir`. Paths are relative to the `wramx` folder (`"data/xp.txt"`);
absolute paths and `..` are refused, folders are created when writing.

### Vectors — `wrvector.inc` (like AMX Mod X's xs.inc)

`vec_set`, `vec_copy`, `vec_add`, `vec_sub`, `vec_scale`, `vec_mad`,
`vec_dot`, `vec_cross`, `vec_length`, `vec_distance`, `vec_normalize`,
`vec_lerp`, `vec_from_yaw`. Also `floatmin`, `floatmax`, `floatclamp`,
`floatatan`, `floatatan2(x, y)`, `floatasin`, `floatacos` as in AMX Mod X's float.inc.

### HUD, crosshair, camera, sound — `wrhud.inc`

| | |
|---|---|
| `wr_draw_text(x, y, color, fmt[], ...)`, `wr_draw_text_ex(x, y, color, align, scale, font, fmt[], ...)` | only in `wr_hud_draw`; pixels; colours `0xAARRGGBB`; scale 1.0 = the game's HUD text size; fonts `WR_FONT_HUGE` (font_h, the HUD font and the default), `WR_FONT_BIG`, `WR_FONT_SMALL` |
| `wr_draw_image(texture[], x, y, w, h, color)` | game textures or your own via `mods/override` |
| `wr_hud_is_hidden()` | the game's Hide HUD option is on -- skip your own HUD |
| `wr_text_width`, `wr_text_height(scale, font)`, `wr_screen_size(&w, &h)`, `wr_precache_texture`, `wr_screen_tint(color)` | |
| `set_hudmessage(r, g, b, Float:x, Float:y, ...)`, `show_hudmessage(id, fmt[], ...)` | AMX Mod X style; x/y 0..1, -1 = centred |
| `wr_crosshair_show(mode)`, `wr_crosshair_color`, `wr_crosshair_scale`, `wr_crosshair_image(texture[])`, `wr_crosshair_pos` | |
| `wr_set_fov(Float:deg)`, `wr_reset_fov()`, `wr_get_fov()`, `wr_is_zoomed()` | a zoom: the game uses 75 (mapped like the game's own FOV: base FOV and widescreen apply) |
| `wr_scope_overlay(bool:show)` | the crossbow's scope |
| `wr_play_sound(name[], Float:volume_db)`, `wr_play_sound_at(name[], Float:origin[3], ...)` | game sounds or `mods/sounds/<name>.wav` |
| `wr_remap_sound(from[], to[])` | the game loads `to` whenever it asks for `from` |
| `wr_music_play(file[], Float:volume_db, bool:fade)`, `wr_music_stop()`, `wr_music_current(out[], len)` | music through the game's own player (DirectShow: mp3, wav, wma...); files from `mods/music/` first, then the game's music folder |
| `wr_music_volume(Float:db)`, `wr_get_music_volume()`, `wr_music_lock(bool:lock)` | the music channel in dB: **0 = full, -100 = silent** (DirectShow cannot go above 0: a positive number is full volume); `lock` holds off the level's own soft/hard/fight changes (released: it plays what the level asked for meanwhile) |
| `wr_music_fade(Float:db, Float:seconds)` | fade the game's own music |
| `wr_music_layer(slot, file[], Float:db, bool:loop)`, `wr_music_layer_volume(slot, Float:db, Float:seconds)`, `wr_music_layer_stop`, `wr_music_layer_get_volume`, `wr_music_layer_playing`, `wr_music_layer_rate` | four more music tracks (slots 0-3) playing beside the game's, each its own player: start two in step, one silent (-100 dB), and crossfade them |
| `wr_music_rate(Float:rate)`, `wr_get_music_rate()` | the track faster/slower (and higher/lower), 0.25 – 4 |
| `wr_sound_pitch(Float:pitch)`, `wr_get_sound_pitch()` | every sound effect's pitch and speed, 0.05 – 4 (`sound_pitch=0` in `wrml.ini` turns the feature off if a sound driver objects) |
| `wr_sound_reload()` | re-read `mods/sounds` now (it is also checked every 1.5 s: drop a .wav in while the game runs) |
| `wr_hud_show(element[], bool:show)`, `wr_hud_visible(element[])`, `wr_hud_color`, `wr_hud_text_color`, `wr_hud_alpha`, `wr_hud_texture(element[], texture[])` | the game's own HUD elements from `ui.tpl`: `hud_wnd`, `health_bar`, `armor_bar`, `ammo_bar`, `money_bar`, `key_bar`, `boss_bar`, `powerup01..03`, `underwater_frame`, `hud_messages`, `blood_pic`... |
| `wr_hud_text(element[], fmt[], ...)`, `wr_hud_icon(element[], texture[], text_color)`, `wr_hud_flash(element[])` | an icon bar's number, its 4x4 icon (`"helf_4x4"`, `"key_4x4"`, `"power_chasi_4x4"`, `"power_qdam_4x4"`, `"power_shield_4x4"`...) and its "changed" flash — in `wr_hud_update` |
| `wr_ui_widescreen(mode)`, `wr_clear_void(bool:on)` | widescreen for the game's own UI (0 stretched — the default, as the game does it; 1 pillarboxed; 2 menus pillarboxed + HUD at the edges — experimental), and black where nothing is drawn instead of the "hall of mirrors" |
| `wr_ui_count()`, `wr_ui_info(i, name[], nlen, cls[], clen, Float:box[4], &flags, &parent, &depth)`, `wr_ui_find(name[])` | the game's UI tree (menus, windows, HUD) with each element's C++ class and its box on the 4:3 design page — see `UI_ELEMENTS.md`, or `ui_tree` in the console |
| `wr_hud_move(element[], Float:dx, Float:dy, Float:scale)`, `wr_hud_move_reset()`, `wr_hud_screen_box(element[], Float:box[4])` | move / resize an element of the game's HUD as it is drawn (design units), and where it is on screen now |
| `wr_menu_open()`, `wr_mp_mode()`, `wr_mp_player_count()`, `wr_ent_cppclass(ent, out[], len)` | a menu is up; multiplayer mode (0 none, 1 single, 2 host, 3 client, 4 dedicated); the C++ class of any entity |
| `wr_set_pain_colors(normal, shield)`, `wr_set_damage_flash(color, Float:seconds)`, `wr_show_pain(color, Float:seconds)` | the pain overlay: ui.tpl's `blood` picture is **white** in the game's data and tinted when shown — `0xFFFF0000` (red) normally, `0x800050C8` (half-transparent blue) while the Unholy Shield is on; plus the full-screen flash `0x28FF1414` for 0.2 s |

### The level debugger — `wrdebug.inc`

| | |
|---|---|
| `wr_dom_kinds()`, `wr_dom_kind(kind, key[], len, label[], len)` | the 11 domain kinds: `dom_vis dom_snd dom_mus dom_msg dom_secret dom_act dom_ai dom_arena dom_clean dom_kill dom_tpt` (the level editor's names) |
| `wr_dom_count(kind)`, `wr_dom_info(kind, i, name[], len, Float:mins[3], Float:maxs[3])` | domains of the level; the result has `WR_DOM_INSIDE` when the player is in it |
| `wr_dom_point(kind, i, j, &Float:x, &Float:z)` | the volume's floor triangles, corner by corner |
| `wr_scene_dom_count(sub[])`, `wr_scene_dom_info(sub[], i, name[], len, mins[3], maxs[3])`, `wr_scene_dom_prop(sub[], i, section[], key[], out[], len)` | domain types of your own: level objects named `..&dom_fov..` (any substring), their box (bit 2: you are inside) and property sheet |
| `wr_scene_prop(section[], key[], out[], len)` | the level's own sheet (the editor's global scene header: `[MUSIC]`, `[WILL_PAYNE]` ...) |
| `wr_world_to_screen(Float:pos[3], &Float:x, &Float:y)` | pixels, through the game camera's own projection; 0 behind the camera |
| `wr_draw_line3d(Float:a[3], Float:b[3], color)`, `wr_draw_box3d(mins, maxs, color)` | lines in the world (the engine's `RenderLine`), in `wr_hud_draw` |
| `wr_engine_stat(WR_STAT_...)` | entities, sound channels, mod models, entity classes, fps, frame ms, domains |
| `wr_level_name(out[], len)` | the level file being played |
| `wr_dbg_event(i, class[], len, Float:pos[3], &Float:age)` | entities appearing (1) and disappearing (-1), newest first |

## 8. Recipes

### Double / triple jump

```pawn
#include <wramx>

new g_jumpsLeft;

public plugin_init() { register_plugin("Triple Jump", "1.0", "me"); }

public wr_frame(Float:dt)
{
    if (!wr_gameplay_active()) return;
    if (wr_is_on_ground()) { g_jumpsLeft = 2; return; }      // 2 extra = triple jump
    if (g_jumpsLeft > 0 && wr_action_pressed(WR_ACT_JUMP))
    {
        g_jumpsLeft--;
        wr_force_jump(9.0);
        wr_play_sound("player_jump_start");
    }
}
```

The full version with cvars is `multijump.sma`.

### Scope on the minigun

```pawn
#include <wramx>

new bool:g_zoomed;

public plugin_init() { register_plugin("Minigun Zoom", "1.0", "me"); }

public wr_frame(Float:dt)
{
    if (!wr_gameplay_active()) return;
    if (wr_get_weapon() != WR_WPN_MINIGUN) { if (g_zoomed) set_zoom(false); return; }
    if (wr_action_pressed(WR_ACT_ZOOM)) set_zoom(!g_zoomed);
}

set_zoom(bool:on)
{
    g_zoomed = on;
    if (on) wr_set_fov(30.0); else wr_reset_fov();
    wr_scope_overlay(on);
    wr_crosshair_show(on ? 0 : -1);
}

public plugin_end() { if (g_zoomed) set_zoom(false); }
```

### A new crosshair

```pawn
#include <wramx>

public plugin_init() { register_plugin("Dot Crosshair", "1.0", "me"); }

public wr_hud_draw()
{
    if (!wr_gameplay_active()) return;
    wr_crosshair_show(0);                         // hide the game's
    new Float:x, Float:y;
    wr_crosshair_pos(x, y);
    wr_draw_text_ex(x, y - 8.0, 0xFF40FF40, WR_ALIGN_CENTER, 0.45, WR_FONT_HUGE, "+");
    wr_draw_text_ex(x - 10.0, y - 8.0, WR_WHITE, WR_ALIGN_RIGHT, 0.45, WR_FONT_HUGE, "(");
    wr_draw_text_ex(x + 10.0, y - 8.0, WR_WHITE, WR_ALIGN_LEFT, 0.45, WR_FONT_HUGE, ")");
}

public plugin_end() { wr_crosshair_show(-1); }
```

Or keep the game's crosshair logic and just swap the picture: put your
texture under `mods/override/` (same folder and format as the game's
`cursor_XX_YY` textures) and call `wr_crosshair_image("my_crosshair")`, or
recolour it with `wr_crosshair_color(0xFFFF8000)`. `crosshairs.sma` has nine
styles.

### Recoil

```pawn
#include <wramx>

public plugin_init() { register_plugin("Kick", "1.0", "me"); }

public wr_weapon_fire(weapon)
{
    switch (weapon)
    {
        case WR_WPN_SHOTGUN:    wr_view_punch(-5.0, random_float(-1.0, 1.0));
        case WR_WPN_MACHINEGUN: wr_view_punch(-0.8, random_float(-0.4, 0.4));
        case WR_WPN_MINIGUN:    wr_view_punch(-0.4, random_float(-0.6, 0.6));
    }
    return PLUGIN_CONTINUE;
}
```

`recoil.sma` adds per-weapon patterns and recovery back to where you aimed.

### Weapon behaviour

```pawn
public plugin_cfg()
{
    wr_set_weapon_prop(WR_WPN_COLT, WPROP_FIRERATE, 8.0);    // faster Colt
    wr_set_weapon_clipsize(WR_WPN_COLT, 30);
    wr_set_projectile_speed(WR_WPN_BAZOOKA, 120.0);          // fast rockets
}
```

### Sounds

```pawn
public plugin_init()
{
    register_plugin("My Sounds", "1.0", "me");
    wr_remap_sound("wpn_colt_shoot", "my_colt");   // plays mods/sounds/my_colt.wav
}

public wr_npc_death(npc, bool:by_player)
{
    if (by_player) wr_play_sound("my_kill_ding");
}

public wr_sound(const name[])
{
    return equal(name, "player_pain_1") ? PLUGIN_HANDLED : PLUGIN_CONTINUE;   // mute one
}
```

New sounds: `mods/sounds/<name>.wav`. A remap target can also be another
game sound. The game caches sounds by name, so call `wr_remap_sound` in
`plugin_init`: a remap applies the next time the sound is loaded (level start,
or after it went unused for 15 s). `sound_pack.sma` reads rules from `sound_rules.cfg` so players
can change sounds without compiling anything.

### Enemies: state and behaviour

```pawn
public wr_npc_damage(npc, Float:damage, attacker, type)
{
    new cls[32];
    wr_ent_classname(npc, cls, charsmax(cls));
    if (equal(cls, "ai_cyclop", 9))
        wr_set_damage(damage * 0.5);                // cyclopes are tougher
    return PLUGIN_CONTINUE;
}

public cmd_infight(id)                              // every enemy attacks the next one
{
    new e = 0, first = 0, prev = 0;
    while ((e = find_ent_by_class(e, "ai_*")))
    {
        if (!wr_npc_alive(e)) continue;
        if (prev) wr_npc_set_target(prev, e); else first = e;
        prev = e;
    }
    if (prev && first && prev != first) wr_npc_set_target(prev, first);
    return PLUGIN_HANDLED;
}
```

### A menu: Kill All Minotaurs

```pawn
#include <wramx>

new g_menu;

public plugin_init()
{
    register_plugin("Kill Menu", "1.0", "me");
    register_concmd("killmenu", "cmd_menu");
    wr_bind_default("F5", "killmenu");
    g_menu = menu_create("^yKill Menu", "menu_handler");
    menu_additem(g_menu, "Kill all minotaurs", "mino");
    menu_additem(g_menu, "^rKill everything", "all");
}

public cmd_menu(id) { menu_display(id, g_menu); return PLUGIN_HANDLED; }

public menu_handler(id, menu, item)
{
    if (item == MENU_EXIT) return PLUGIN_HANDLED;
    new access, info[8];
    menu_item_getinfo(menu, item, access, info, charsmax(info));
    new e = 0, n = 0;
    while ((e = find_ent_by_class(e, equal(info, "mino") ? "ai_mino*" : "")))
        if (wr_is_npc(e) && wr_npc_alive(e)) { wr_kill_npc(e); n++; }
    client_print(id, print_center, "%d killed", n);
    return PLUGIN_HANDLED;
}
```

### A new enemy class

```pawn
#include <wramx>

public plugin_init()
{
    register_plugin("Brute", "1.0", "me");
    wr_register_class("ai_brute", "ai_mino");      // a minotaur under a new name
}

public wr_npc_damage(npc, Float:damage, attacker, type)
{
    new cls[32];
    wr_ent_classname(npc, cls, charsmax(cls));
    if (equal(cls, "ai_brute")) wr_set_damage(damage * 0.5);   // twice as tough
    return PLUGIN_CONTINUE;
}
```

The new class has the base's behaviour; everything else (speed, damage,
sounds, explosions, animations) is added by the plugin, keyed on the class
name. `kamikaze.sma` is the full example. A different model must have the
base class's animation sequences.

### A sound for as long as an animation plays

```pawn
#include <wramx>

public wr_frame(Float:dt)
{
    new e = 0;
    while ((e = find_ent_by_class(e, "ai_rat")))
    {
        new run = wr_anim_find(e, "TROT");
        if (run >= 0 && wr_anim_get(e) == run && wr_npc_alive(e))
            wr_ent_sound(e, "rat_squeak", WR_SND_KEEP);   // carries on, never restarts mid-way
    }
}
```

`anim_sounds.sma` does this from a config file for any class.

### Timers

```pawn
set_task(1.0, "tick", 100, "", 0, "b");        // every second, forever
set_task(3.0, "once");                         // once, in 3 s
remove_task(100);
```

### Slow motion, stopped time, fast forward, rewind

```pawn
wr_set_timescale(0.3, 0.8);    // world at 30 %, the player at 80 % of real speed
wr_set_timescale(0.0, 1.0);    // the world stops, you keep moving at full speed
wr_set_timescale(2.5);         // fast forward: everything, you too, at 2.5x
wr_set_timescale(2.5, 1.0);    // the world at 2.5x around you
wr_set_timescale(1.0);         // back to normal

wr_time_record(10);            // keep the last 10 s (once, e.g. in plugin_cfg)
wr_time_rewind(true, 1.5);     // play them backwards at 1.5x real time...
wr_time_rewind(false);         // ...and go on from there
wr_sound_pitch(0.5);           // sounds an octave down while it's slow
```

Requests from all plugins and mods are combined (a slow-down wins over a
speed-up, the slowest slow-down over the others), and the game's Hourglass
powerup keeps working. `timeshift.sma` puts all of it together.

### A weapon of your own

There are 11 weapon slots in the game; a twelfth is a plugin that holds the
shovel, hides it, cancels its swing and does the attack itself
(`zeus_hand.sma` is the full version, WR Studio has a template):

```pawn
new bool:g_active, g_mana = 100;
public wr_weapon_shoot(weapon) { return (g_active && weapon == WR_WPN_SHOVEL) ? PLUGIN_HANDLED : PLUGIN_CONTINUE; }
public wr_hud_update() { if (g_active) wr_hud_text("ammo_bar", "%d", g_mana); }
// take it out:  wr_set_weapon(WR_WPN_SHOVEL, 0); wr_hide_weapon(true); g_active = true;
// fire:         in wr_frame: if (wr_action_down(WR_ACT_FIRE)) ... wr_aim_target(), wr_trace_line(), wr_damage_ent()
```

### Saving state with the game

```pawn
new g_kills;
public wr_save() { wr_data_set_num("kills", g_kills); }
public wr_load() { g_kills = wr_data_get_num("kills"); }
```

## 9. Example plugins

This package has no finished plugins, so nothing changes in the game until you add one. To start, use **File → New from
template** in WR Studio, or the recipes in §8. Some names of older sample plugins are still mentioned below as examples.

## 10. Config files

**`wramx/configs/plugins.ini`** — one `.wrx` per line, loaded top to bottom.
`;` at the start of a line disables it. `debug` after the name adds a
backtrace (the chain of calling functions) to run-time error messages:

```
kill_minos.wrx
my_plugin.wrx debug
;hello_world.wrx
```

**`wramx/configs/wramx.cfg`** — every cvar a plugin registers is appended here
with its default and description the first time. Edit the values; the file is
executed after `plugin_init` and before `plugin_cfg`, and again whenever you
save it while the game runs. It is a console script, so any command works.

**`wramx/configs/core.ini`** — `hot_reload=1` reloads a plugin when its `.wrx`
changes and re-reads `plugins.ini` / `wramx.cfg` when saved (checked twice a
second).

**`wrml.ini`** (next to the exe) — loader settings: `console_key`,
`console_pause`, `data_overrides`, `overrides`, `mods_dir`, `chain`,
`widescreen` (1: real aspect ratio + Hor+), `ui_widescreen` (0 default; experimental 2: menus
pillarboxed, HUD at the edges; 1: both pillarboxed; 0: stretched),
`clear_void` (1: black instead of the hall of mirrors), `fov` (75 = the
game's), `sound_pitch` (1: sound effects can change pitch).

## 11. Troubleshooting

* **Nothing happens** — look at `wrml.log` next to `WillRock.exe`, or type
  `wr_plugins` in the console.
* **"plugin uses natives this runtime doesn't have"** — the plugin calls a
  function that doesn't exist (usually a typo in a `native` line, or an AMX
  Mod X module function). The console lists the missing names.
* **"run time error 4 (Array index out of bounds) at my_plugin.sma(42),
  function foo"** — the line that failed. Add `debug` in `plugins.ini` to see
  who called it. Other errors: 3 stack/heap collision (a huge local array:
  make it global or `static`), 11 divide by zero, 10 a native rejected its
  arguments (the reason is printed just above).
* **warning 213: tag mismatch** — mixing `Float:` and integers. Use
  `float(n)` / `floatround(f)`, or give the variable the right tag.
* **warning 203/204: symbol is never used** — harmless.
* **error 025: function heading differs from prototype** — a forward
  (`wr_frame`, `wr_npc_death`...) must be written with exactly the parameter
  names of its declaration in `wramx.inc` (`wr_frame(Float:dt)`, not
  `wr_frame(Float:delta)`).
* **error 017: undefined symbol** — a typo, or an AMX Mod X module function
  WRAMX does not have. WR Studio's function list shows what exists.
* **Movement feels too strong/weak or changes in slow motion** — scale by
  `wr_frametime()` (the player's clock), not by `wr_frame`'s `dt`.
* **Drawing does nothing** — drawing only works inside `wr_hud_draw()`.
* **A menu doesn't react to number keys** — the handler must be `public` and
  the name given to `menu_create` must match.

## 12. What is tested and what needs a playtest

The runtime was tested inside the real `WillRock.exe` (under wine, with the
game's data replaced by test objects): plugin loading and failure reporting,
all string/format functions, cvars and `wramx.cfg`, console commands and
binds, tasks, menus (open, select, number keys blocked), NPC search and
control, kill/damage messages through the game's damage path, damage and
death forwards, weapon fire forward, weapon and player natives, projectile
speed patches, save/load data, hot reload and run-time error line numbers.
WR Studio and `wrxcc.exe` were run under wine.

Also tested in the exe: entity class registration through the game's own
`entRegisterClass` (record copied from the base, default template resolved
by `entGetClassTplName`), the kamikaze exploding next to the player through
the game's damage path, animation sequences through `animINST::SetAnimSeq`
(names, find, hold, release), music through the real `_sndSYSTEM` vtable
(play, the level's change reported, held off while locked, replayed on
release, `mods/music` lookup), and GoldSrc movement through real player
frames: acceleration to exactly max speed, friction to a stop, air strafing
capped without turning and gaining speed while turning, a bunny hop with no
friction on the jump frame.

Also tested in the exe: the weapon `Shoot`/`ProcessSHOOT` hooks (aim point,
origin and direction from the weapon, a message the hook must not read),
spawn refusal without a scene, the physics literals changing and restoring in
the game's code, file natives and their sandbox, vector stocks, console
scrolling by keys and by the mouse wheel as the game's input sees it, and the
five example mods above loaded and driven by real game events (deaths,
frames, actions, commands, menus).

Also tested in the exe: projectiles and spawned entities naming their
template the way the game does (the GPF at 004BBFAE came from a class with
no template), sounds on entities (the channel built like the minotaur's,
registered on the entity, re-used, forgotten once the entity's TERM deleted
it, the kamikaze screaming through it every frame), domains of every kind
read from lists laid out like the engine's (a list with the wrong vtable is
ignored), world-to-screen through the camera's own `TransformPoint` /
`ProjPoint`, the live snapshot file and a command arriving from a tool, the
spawn log, the overlay drawing every panel, and strafing left/right the right
way round in GoldSrc movement.

Also tested in the exe (phase 11): the Hor+ FOV mapping at 16:9 (75 → 91.3,
base 90 → 106.3, cutscenes kept), the look-limit literals, the pain overlay
and flash patches, the weapon model hidden and given back on a switch,
taking a weapon, revive (only when dead; the death camera cleared), the
kill guard, recording and rewinding the player (and the history after the
rewind point dropped), ray casts and the crosshair entity without a scene,
`timeshift.sma` driving the world to 2x and to a stop with the sound
following, `willpayne.sma`'s bullet time and its pitch, and `player_tweaks`
cvars reaching the game's code.

Also tested in the exe (phase 12): three crossbow-style zooms leave the
FOV where it was, "fov" typed in a menu changes the game's camera and not
the UI's, the pillarbox maths and the mouse mapped into it, the HUD anchored
left / right / stretched and moved elements (screen boxes), the UI tree and
class names, the colour clear patch, the draw and UI hooks in place, a
buffer played while slowed getting its own rate back, a pitch change
bending a sounding buffer, and a mod model registered with the level.

Also tested in the exe (phase 14): projectiles held by a stopped world and
by a plugin and running again after, sound channels timed at their
buffer's real pitch (fractions kept), the music's rate set from a worker
thread without the game waiting (the newest rate wins, references
balanced), the player's body hooked onto the player's clock, every new
AMX Mod X native (arrays and sorting, tries and snapshots, data packs,
stacks, multi and one-plugin forwards with arrays and by-reference values,
callfunc, dynamic natives given by a plugin listed **after** the one using
them, get_string/set_string/set_array/byref/vdformat in a native's handler,
cvar hooks and bound variables, nvault written, pruned and read back,
regex, JSON parsed with comments, edited with dot notation, written to a
file and read back equal, `%L` translations in two languages, `vformat`),
and the game modes: a mode's warmup, its round running, switching modes,
stopping; effects, shop, spells and panic loaded together.

Not verifiable without the game's data files, so worth checking in play:
exact text/image placement and fonts on the HUD, how crosshair and scope
overlay look, sound playback and remapping, the feel of jump, recoil, zoom
and physics values, how a model riding on a projectile looks, and entities
spawned with `wr_spawn_ent` (they have no level waypoints), how the
kamikaze plays with the rat's AI, music playback and fades, how the
GoldSrc movement feels with the game's collision, and from phase 11: HUD
elements changed in play (text, icons), how enemies look rewinding, sound
pitch on your sound card, widescreen menus (pillarboxed 3D menu parts,
clicks), the HUD at the edges, Zeus' Hand's bolts, rigid-body spawns, the
grappling hook's feel, and from phase 14: how the game modes play in
real levels (where treasure lands, the lava height, enemy spawns), the
shop menu, spells, panic drops. The addresses these use are checked against the executable
at build time and again before each patch is applied, so a mismatch disables
that feature and logs it instead of crashing.

## 13. AMX Mod X: what carries over

WRAMX implements AMX Mod X's core with the same names, arguments and return
values, so its plugins, tutorials and habits carry over. What exists:

| AMX Mod X | WRAMX |
|---|---|
| `amxmodx.inc` core: plugins, cvars (`register_cvar`, `get_pcvar_*`, `hook_cvar_change`, `bind_pcvar_*`), commands, `server_cmd`, `set_task`, `format`/`formatex`/`vformat`/`vdformat`, strings incl. `strcmp`, files, `log_amx` | ✓ (`#include <wramx>`; `#include <amxmodx>` also works) |
| newmenus (`menu_create` ...), HUD messages | ✓ |
| `cellarray.inc` (`ArrayCreate` ... `ArraySort`/`ArraySortEx`), `celltrie.inc` (`TrieCreate` ... snapshots), `cellstack.inc`, `datapack.inc` | ✓ (included by `wramx.inc`) |
| `CreateMultiForward`, `CreateOneForward`, `ExecuteForward`, `PrepareArray`, `DestroyForward` (`ET_*`, `FP_*`) | ✓ |
| `register_native` (style 0), `register_library`, `LibraryExists`, `set_native_filter`, `get_param`, `get_param_f`, `get_param_byref`, `set_param_byref`, `get_string`, `set_string`, `get_array(_f)`, `set_array(_f)`, `vdformat`, `plugin_natives()` | ✓ — style 1 natives are not supported |
| `callfunc_begin(_i)`, `callfunc_push_*`, `callfunc_end`, `get_func_id`, `get_plugin`, `find_plugin_byfile`, `is_plugin_loaded` | ✓ |
| `nvault.inc` | ✓ files in `wramx/data/vault/` |
| `regex.inc` | ✓ ECMAScript syntax (PCRE-like for everyday patterns); `\` is Pawn 4's escape, so a digit is `"\\d"` |
| `json.inc` (1.9) | ✓ parse (with comments), read, edit with dot notation, write to a string or file |
| `register_dictionary`, `%L`, `LANG_SERVER`, `LookupLangKey` | ✓ files in `wramx/data/lang/`, language from the cvar `amx_language` |
| `fakemeta`, `hamsandwich`, `engine`, `fun`, `cstrike` | the `wr*` natives and forwards (§6, §7): entities, damage, physics, weapons, models, projectiles, traces |
| `register_event`, `register_message`, `message_begin` | the `wr_*` forwards; there is no network protocol in single player |
| admin system, `get_user_flags`, votes, multiple players | one player: not applicable |
| `sqlx`, `sockets`, `geoip` | not available (use files, nvault or JSON) |

Hedgefog's AMX Mod X modding kit (custom entities, rounds, states, player
effects, shops, waypoint markers ...) shaped the APIs below.

## 14. Plugins working together: APIs and forwards

A plugin can give natives to other plugins — an API — and call publics in
all of them. The runtime first runs every plugin's `plugin_natives`, then
links natives, then runs `plugin_init`: the order in `plugins.ini` does not
matter.

### An API plugin

```pawn
#include <wramx>

new g_fwdBonus;

public plugin_natives()
{
    register_library("bonus");
    register_native("bonus_give", "native_bonus_give");
}

public plugin_init()
{
    register_plugin("Bonus API", "1.0", "you");
    // bonus_on_give(amount) in every plugin, PLUGIN_HANDLED stops it
    g_fwdBonus = CreateMultiForward("bonus_on_give", ET_STOP, FP_CELL);
}

// bonus_give(amount, const reason[]) -> 1 if given
public native_bonus_give(plugin_id, argc)
{
    new amount = get_param(1), reason[32], ret;
    get_string(2, reason, charsmax(reason));
    ExecuteForward(g_fwdBonus, ret, amount);
    if (ret == PLUGIN_HANDLED) return 0;
    wr_set_health(wr_get_health() + float(amount));
    client_print(0, print_center, "+%d health: %s", amount, reason);
    return 1;
}
```

Users declare the native (best in an include file of yours) and call it:

```pawn
#include <wramx>
native bonus_give(amount, const reason[]);

public wr_npc_death(npc, bool:by_player)
{
    if (by_player) bonus_give(5, "a kill");
}
```

A native that may be missing (its plugin not loaded) needs a filter, else
the plugin using it does not load:

```pawn
#include <wramx>
native bonus_give(amount, const reason[]);

public plugin_natives() set_native_filter("native_filter");
public native_filter(const name[], index, trap) { return PLUGIN_HANDLED; }

public wr_player_land()
{
    if (LibraryExists("bonus")) bonus_give(1, "a landing");
}
```

### Containers, storage, text

```pawn
#include <wramx>
#include <nvault>
#include <json>

public plugin_init()
{
    // a list of names, sorted
    new Array:names = ArrayCreate(32);
    ArrayPushString(names, "minotaur");
    ArrayPushString(names, "cyclops");
    ArraySort(names, "by_name");
    ArrayDestroy(names);

    // a map from key to value
    new Trie:kills = TrieCreate();
    TrieSetCell(kills, "ai_mino", 3);
    new n;
    if (TrieGetCell(kills, "ai_mino", n)) server_print("%d minotaurs", n);
    TrieDestroy(kills);

    // kept on disk across games
    new v = nvault_open("myplugin");
    nvault_set(v, "best", "1200");
    server_print("best %d", nvault_get(v, "best"));
    nvault_close(v);

    // settings from a JSON file
    new JSON:cfg = json_parse("configs/myplugin.json", true, true);
    if (cfg != Invalid_JSON)
    {
        server_print("speed %f", json_object_get_real(cfg, "player.speed", true));
        json_free(cfg);
    }
}

public by_name(Array:array, item1, item2, const data[], size)
{
    new a[32], b[32];
    ArrayGetString(array, item1, a, charsmax(a));
    ArrayGetString(array, item2, b, charsmax(b));
    return strcmp(a, b);
}
```

## 15. New for Will Rock 1.2

These need the 1.2 files. With the February 2003 or 1.0 files, a plugin that uses one of them does not load.

### The level, Will's body, pickups, players — `wrworld.inc` and `wrmore.inc`
Every function is explained in the two files; this is the overview.

| What | Natives | Events |
|---|---|---|
| Body | `wr_body_turning` `wr_body_legs` `wr_third_person` `wr_set_skin` `wr_body_pose` `wr_camera_roll` | |
| Player | `wr_is_crouching` `wr_water_state` `wr_in_water` `wr_has_key` `wr_set_key` `wr_start_reload` | `wr_player_death` `wr_player_water` `wr_player_crouch` |
| Pickups | | `wr_pickup_weapon` `_ammo` `_key` `_money` `_treasure` `_powerup` (each can be refused) |
| Weapons | | `wr_weapon_switch` `wr_weapon_reload` `wr_weapon_empty` |
| Level | `wr_script_run` `wr_script_find` `wr_script_name` `wr_script_locks` `wr_break` `wr_level_stats` `wr_level_time` `wr_restart_level` `wr_save_game` `wr_load_last` | `wr_script_event` `wr_script_command` `wr_area_enter` `wr_area_leave` `wr_wave_start` `wr_wave_end` `wr_secret_found` |
| Cutscenes, altars | `wr_cutscene_play` `wr_cutscene_skip` `wr_cutscene_name` `wr_cutscene_playing` | `wr_cutscene_start` `wr_cutscene_end` `wr_altar_use` |
| Enemies | `wr_npc_wake` `wr_npc_sleep` `wr_npc_awake` `wr_npc_push` `wr_nearest_npc` `wr_boss_bar` (any enemy) `wr_boss_bar_set` (any number) | `wr_npc_spotted` |
| Multiplayer (host only, after `wr_allow_multiplayer()`) | `wr_clients` `wr_client_name` `wr_client_stats` | `wr_client_join` `_leave` `_spawn` `_kill` `_score` |
| Your data on an entity | `wr_ent_set_data` `wr_ent_get_data` `wr_ent_set_data_str` `wr_ent_get_data_str` `wr_ent_has_data` | |
| Tools | `open_dir` `next_file` `close_dir` `set_pcvar_bounds` `SortIntegers` `SortFloats` `vec_to_yaw` `vec_to_pitch` `vec_from_angles` | |

Opening a door from a plugin: `wr_script_run("Actor_door_01", "UNLOCK"); wr_script_run("Actor_door_01", "OPEN");`
The names of a level's doors, areas and waves are the object names in the level editor; `wr_script_name` lists them too.

### Plugin models lit like enemies

A model from `wr_model_create` gets the light of the floor under it, as enemies do, when its sheet says
`[LIGHTING] kD = 1` and `floorLight = 1`. It is read when the model is made and again on `wr_model_move`
(at most every 0.2 s): move it to where it already is to follow changing light. 1.2 only.
`model_light_log 1` logs each colour.

### The game itself: names, hooks, calls (`wrengine.inc`)

Will Rock 1.2 only. `scripting\game_source\_README.txt` lists the game's C++ files; each file's .txt has its functions with
a ready hook. `configs\game_1.2.txt` is the same for the machine.

```pawn
#include <wramx>
public plugin_init()
{
    register_plugin("Live", "1.0", "me");
    wr_hook("plrPLAYER::ProcessInput", "on_move");
}
public on_move(player)
{
    if (wr_get_f(player, "plrPLAYER", "floorHeight") > 5.0) wr_tip(1.0, "high up");
    return PLUGIN_CONTINUE;
}
```

- Handlers: `PLUGIN_CONTINUE` lets the game's function run, `wr_hook_return(x)` replaces it, `wr_hook_orig()` runs it now,
  `wr_hook_set_arg(i, x)` changes an argument. Hooks and `wr_mem_patch` end with the plugin.
- `wr_call(wr_func("Class::Name"), WR_THISCALL, object, ...)` calls a function; `wr_get` / `wr_set` / `wr_global` read and write.
- Console: `wr_files`, `wr_find <part>`, `wr_watch <function>`.
- `wr_tip(seconds, "...")` writes where "press E to use" is shown.
- A second model in the hands: `wr_hand_model`, `wr_hand_pose`, `wr_hand_fire`; bullets: `forward wr_bullet`, `wr_get_bullet`.
- A hook that never fires: the compiler copied that function into its callers. Hook something it calls.

### Entities with behaviour, blasts, glow, effects, levels (`wrents.inc`)

Will Rock 1.2. `#include <wramx>` already brings it in.

**Told about every entity**

| public in your plugin | when |
|---|---|
| `wr_ent_spawn(ent, const classname[])` | one was made (the level's own too), on the next frame |
| `wr_ent_removed(ent, const classname[], Float:x, Float:y, Float:z)` | one goes; not when the whole level does |
| `wr_ent_use(ent)` | USE on a button, altar, lever; `return PLUGIN_HANDLED` stops it |
| `wr_level_end(const next[])` | the level ends, everything is still there; `next` is "" on the way to the menu |

**On one entity** - ends with the entity, your plugin or the level:

```pawn
wr_set_think(ent, "my_think", 0.1);                       // public my_think(ent), 10 times a second of game time
wr_set_touch(ent, "my_touch", 1.5, WR_TOUCH_NPC);         // public my_touch(ent, other), when one comes near
wr_set_use(ent, "my_use", "PRESS USE TO TAKE IT", 3.0);   // public my_use(ent, player), with the tip
wr_ent_render(ent, WR_RENDER_BRIGHT, 80, 255, 80);        // or _TINT, _GLOW, with an alpha; _NORMAL puts it back
wr_remove_ent(ent);
```

Touch goes by distance to the entity's origin, not by its shape. An empty handler ("") ends think, touch or use.
An arena counts the deaths of its enemies: use `wr_kill_npc` for those, not `wr_remove_ent`.

**Blasts and effects**

```pawn
wr_effect(WR_FX_EXPLOSION, origin);                       // the picture (17 to choose from in wrents.inc)
wr_play_sound_at("wpn_bomb_explode", origin);             // the sound
wr_radius_damage(origin, 40.0, 6.0);                      // the damage; walls stop it, the player is spared
new list[16], n = wr_find_in_sphere(origin, 10.0, list, 16, "ai_mino*");   // nearest first
```

**Levels**: `wr_change_level("lev_1_2_atrium")` goes there at once; `wr_change_level("lev_1_2_atrium", true)` shows the
level-complete screen first. Single player; the level must be in the folder of the one being played.
