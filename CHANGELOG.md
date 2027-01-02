# Changelog

## 1.4 (2 January 2027)

### WR Studio

- Make a standalone mod (F9): your plugins and their sounds, textures and models become one mod that players just copy
  into their game. They need no `wramx` folder and get no console. The guide is in `SCRIPTING.md`, part 3

### For plugins, on Will Rock 1.2

- Standalone mods work together, also beside a normal install. A plugin that already runs is not loaded twice
- A standalone mod keeps its saved files in a folder of its own

### Game source window

- Two files of the rebuilt 1.2 source are corrected: particle colours and the default menu font

The February 2003 and 1.0 files are the same as before.

## 1.3 (31 December 2026)

The main files are now for Will Rock 1.2. The February 2003 and 1.0 files are the same as before.

### WR Studio

- The game's own C++ source in a window (F10): go to a definition, search all files, put a hook into your plugin (F9)
- F5 starts the game, Shift+F5 starts it in a level you choose
- A backup of every save (the last 20), recent files, a list of the functions in your plugin
- About a third of the size

### For plugins, on Will Rock 1.2

- Hook, call and read nearly any function, field or global of the game by name
- Told about every entity: made, removed, used, touched; with your own data on it
- Blasts, 17 effects, glow and tint, bullets, a second model in the hands
- Run a level's scripts, open doors, break things, start cutscenes, change the level
- Events for areas, waves, secrets, altars, pickups, reloads, switching weapons, water and crouching
- The boss bar for any enemy or number
- Will's body: turning, legs, pose, skin, third person
- Plugin models take the light of the floor they stand on
- Multiplayer events for the host, when a plugin asks for them
- Folder listing, setting limits, sorting and more small tools

### Fixed

- `wr_npc_damage` never came on 1.2

## 1.2 package (19 December 2026)

The first public package.