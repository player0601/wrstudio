#!/bin/sh
set -e
HERE=$(cd "$(dirname "$0")/.." && pwd)
EXE="$HERE/../db/WillRock.exe"
T=$(mktemp -d)
cp "$EXE" "$T/"
cp "$HERE/build/selftest/dinput.dll" "$T/"
mkdir -p "$T/mods"
cp "$HERE/build/game/mods/powerup_toggle.dll" "$HERE/build/extras/willpayne_c/willpayne.dll" "$HERE/build/game/mods/"*.ini "$HERE/build/extras/willpayne_c/willpayne.ini" "$T/mods/"
cp "$HERE/config/wrml.ini" "$T/"
mkdir -p "$T/wramx/plugins" "$T/wramx/configs"
printf 'selftest.wrx debug\nkill_minos.wrx\nbad.wrx\narena.wrx\ngungame.wrx\nannouncer.wrx\njetpack.wrx\nsurvival.wrx\nxp_levels.wrx\nkamikaze.wrx\ngoldsrc_movement.wrx\nmusic_player.wrx\nanim_tool.wrx\nlevel_debugger.wrx\nanim_sounds.wrx\ntimeshift.wrx\nzeus_hand.wrx\nplayer_tweaks.wrx\nspawner.wrx\nwillpayne.wrx\nhud_editor.wrx\ngrapple.wrx\ndeath_music.wrx\nhealth_icons.wrx\nst_api.wrx\ngamemodes.wrx\neffects.wrx\nshop.wrx\nspells.wrx\ncollector.wrx\nlava_floor.wrx\npanic.wrx\n' > "$T/wramx/configs/plugins.ini"
cp "$HERE/build/game/mods/wramx.dll" "$T/mods/"
"$HERE/build/linux/wrxcc" -i"$HERE/wramx/include" "$HERE/tests/pawn/wramx_selftest.sma" -o"$T/wramx/plugins/selftest.wrx" -v0
"$HERE/build/linux/wrxcc" -i"$HERE/wramx/include" "$HERE/tests/pawn/st_api.sma" -o"$T/wramx/plugins/st_api.wrx" -v0
cp "$HERE/build/game/wramx/plugins/kill_minos.wrx" "$HERE/build/game/wramx/plugins/arena.wrx" "$T/wramx/plugins/"
for m in gungame announcer jetpack survival xp_levels kamikaze goldsrc_movement music_player anim_tool level_debugger anim_sounds timeshift zeus_hand player_tweaks spawner willpayne hud_editor grapple death_music health_icons gamemodes effects shop spells collector lava_floor panic; do cp "$HERE/build/game/wramx/plugins/$m.wrx" "$T/wramx/plugins/"; done
printf '#include <wramx>\nnative not_a_real_native();\npublic plugin_init() { not_a_real_native(); }\n' > "$T/bad.sma"
"$HERE/build/linux/wrxcc" -i"$HERE/wramx/include" "$T/bad.sma" -o"$T/wramx/plugins/bad.wrx" -v0
mkdir -p "$T/mods/override/data"
echo "override" > "$T/mods/override/data/selftest_override.txt"
export WINEPREFIX="${WINEPREFIX:-$HOME/.wine-wrml}" WINEDEBUG=${WINEDEBUG:--all} WINEDLLOVERRIDES="dinput=n,b;mscoree,mshtml="
export WRML_SELFTEST=1
cd "$T"
set +e
timeout 120 wine WillRock.exe >/dev/null 2>"${WINE_ERR:-/dev/null}"
rc=$?
set -e
cat wrml.log
echo "exit code: $rc"
cp wrml.log "$HERE/build/selftest/wrml.log"
rm -rf "$T"
[ "$rc" = "0" ]
