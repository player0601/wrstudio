#pragma once

struct Template { const char *menu; const char *file; const char *text; };

static const Template TEMPLATES[] = {
{ "Empty plugin", "my_plugin.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My Plugin", "1.0", "me");
}
)" },

{ "Console command + cvar", "my_command.sma",
R"(#include <wramx>

new g_pAmount;

public plugin_init()
{
    register_plugin("My Command", "1.0", "me");
    g_pAmount = register_cvar("my_amount", "25", FCVAR_ARCHIVE, 0.0, "health given by my_heal");
    register_concmd("my_heal", "cmd_heal", -1, "my_heal [amount] - heal the player");
    wr_bind_default("F7", "my_heal");
}

public cmd_heal(id)
{
    new Float:amount = read_argc() > 1 ? read_argv_float(1) : get_pcvar_float(g_pAmount);
    wr_set_health(wr_get_health() + amount);
    client_print(id, print_center, "+%.0f health", amount);
    return PLUGIN_HANDLED;
}
)" },

{ "Menu", "my_menu.sma",
R"(#include <wramx>

new g_menu;

public plugin_init()
{
    register_plugin("My Menu", "1.0", "me");
    register_concmd("my_menu", "cmd_menu", -1, "open my menu");
    wr_bind_default("F8", "my_menu");

    g_menu = menu_create("^yMy Menu", "menu_handler");
    menu_additem(g_menu, "Give 100 health", "health");
    menu_additem(g_menu, "Give all weapons", "weapons");
    menu_additem(g_menu, "^rGod mode on/off", "god");
}

public cmd_menu(id)
{
    menu_display(id, g_menu);
    return PLUGIN_HANDLED;
}

public menu_handler(id, menu, item)
{
    if (item == MENU_EXIT)
        return PLUGIN_HANDLED;

    new access, info[16];
    menu_item_getinfo(menu, item, access, info, charsmax(info));

    if (equal(info, "health"))
        wr_set_health(100.0);
    else if (equal(info, "weapons"))
        for (new w = WR_WPN_COLT; w <= WR_WPN_ATOMICGUN; w++)
            wr_give_weapon(w, 50.0);
    else if (equal(info, "god"))
        wr_set_godmode(!wr_get_godmode());

    menu_display(id, menu);        // keep it open
    return PLUGIN_HANDLED;
}
)" },

{ "HUD drawing", "my_hud.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My HUD", "1.0", "me");
}

// called every rendered frame: the only place drawing works
public wr_hud_draw()
{
    if (!wr_gameplay_active())
        return;
    new w, h;
    wr_screen_size(w, h);
    wr_draw_text_ex(float(w) - 10.0, 10.0, WR_YELLOW, WR_ALIGN_RIGHT, 1.0, WR_FONT_HUGE,
                    "HP %.0f  |  %s", wr_get_health(), wr_is_on_ground() ? "ground" : "air");
}
)" },

{ "Timer task", "my_timer.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My Timer", "1.0", "me");
    set_task(10.0, "task_regen", 0, "", 0, "b");      // every 10 s, forever
}

public task_regen(id)
{
    if (wr_is_alive() && wr_get_health() < 50.0)
    {
        wr_set_health(wr_get_health() + 5.0);
        client_print(0, print_center, "Regenerating...");
    }
}
)" },

{ "Weapon behaviour", "my_weapon.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My Weapon", "1.0", "me");
}

public plugin_cfg()
{
    // double the machinegun's damage, faster rockets
    wr_set_weapon_prop(WR_WPN_MACHINEGUN, WPROP_DAMAGE,
                       wr_get_weapon_prop(WR_WPN_MACHINEGUN, WPROP_DAMAGE) * 2.0);
    wr_set_projectile_speed(WR_WPN_BAZOOKA, 90.0);
}

// every shot
public wr_weapon_fire(weapon)
{
    if (weapon == WR_WPN_SHOTGUN)
        wr_view_punch(-4.0, random_float(-1.0, 1.0));     // recoil
    return PLUGIN_CONTINUE;
}
)" },

{ "Enemy control", "my_enemies.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My Enemies", "1.0", "me");
    register_concmd("slow_minos", "cmd_slow", -1, "minotaurs move at half speed");
}

public cmd_slow(id)
{
    new ent = 0, n = 0;
    while ((ent = find_ent_by_class(ent, "ai_mino*")))
    {
        if (wr_npc_alive(ent))
        {
            wr_npc_set_speed(ent, 0.5);
            n++;
        }
    }
    client_print(id, print_center, "%d minotaurs slowed", n);
    return PLUGIN_HANDLED;
}

// enemies take double damage from the player
public wr_npc_damage(npc, Float:damage, attacker, type)
{
    if (attacker == wr_player())
        wr_set_damage(damage * 2.0);
    return PLUGIN_CONTINUE;
}
)" },

{ "Projectile + model", "my_projectile.sma",
R"(#include <wramx>

// the Colt fires a tumbling medkit that flies like a rocket
public plugin_init()
{
    register_plugin("My Projectile", "1.0", "me");
}

// wr_weapon_shoot: the weapon's attack really happens
public wr_weapon_shoot(weapon)
{
    if (weapon != WR_WPN_COLT)
        return PLUGIN_CONTINUE;
    new Float:origin[3], Float:dir[3];
    wr_get_shot(origin, dir);                       // weapon tip -> crosshair
    wr_spawn_projectile("sfx_bsk_bullet", "item_medkit", origin, dir, 45.0, 40.0);
    return PLUGIN_HANDLED;                          // instead of the bullet
}
)" },

{ "Player physics", "my_physics.sma",
R"(#include <wramx>

// moon gravity on F9
new bool:g_moon;

public plugin_init()
{
    register_plugin("My Physics", "1.0", "me");
    register_concmd("moon", "cmd_moon", -1, "toggle low gravity");
    wr_bind_default("F9", "moon");
}

public cmd_moon(id)
{
    g_moon = !g_moon;
    wr_set_physics(WR_PHYS_GRAVITY, g_moon ? 8.0 : 30.0);
    wr_set_physics(WR_PHYS_JUMP_SPEED, g_moon ? 14.0 : 10.0);
    client_print(id, print_center, g_moon ? "Moon gravity" : "Normal gravity");
    return PLUGIN_HANDLED;
}

public plugin_end() { wr_reset_physics(); }
)" },

{ "Files and data", "my_files.sma",
R"(#include <wramx>

// counts kills across sessions in wramx/data/kills.txt
new g_total;

public plugin_init()
{
    register_plugin("My Files", "1.0", "me");
    new line[32], len;
    if (read_file("data/kills.txt", 0, line, charsmax(line), len))
        g_total = str_to_num(line);
}

public wr_npc_death(npc, bool:by_player)
{
    if (!by_player) return;
    g_total++;
    new line[32];
    num_to_str(g_total, line, charsmax(line));
    write_file("data/kills.txt", line, 0);
}
)" },

{ "New enemy class", "my_enemy.sma",
R"(#include <wramx>

// "ai_brute": a minotaur that is twice as tough and a bit slower.
// It can be placed in levels (editor class name ai_brute) or spawned.
public plugin_init()
{
    register_plugin("My Enemy", "1.0", "me");
    wr_register_class("ai_brute", "ai_mino");            // same behaviour, new name
    register_concmd("brute", "cmd_spawn", -1, "spawn a brute in front of you");
}

public wr_frame(Float:dt)
{
    new e = 0;
    while ((e = find_ent_by_class(e, "ai_brute")))
        if (wr_npc_alive(e) && wr_npc_get_speed(e) != 0.8)
            wr_npc_set_speed(e, 0.8);
}

public wr_npc_damage(npc, Float:damage, attacker, type)
{
    new cls[32];
    wr_ent_classname(npc, cls, charsmax(cls));
    if (equal(cls, "ai_brute"))
        wr_set_damage(damage * 0.5);
    return PLUGIN_CONTINUE;
}

public cmd_spawn(id)
{
    new Float:me[3], Float:look[3], Float:pos[3], Float:back[3];
    wr_get_origin(me);
    wr_get_aim_vector(look);
    look[1] = 0.0;
    vec_mad(me, look, 10.0, pos);
    vec_scale(look, -1.0, back);
    if (!wr_spawn_ent("ai_brute", "", pos, back))
        client_print(id, print_center, "Could not spawn - see wrml.log");
    return PLUGIN_HANDLED;
}
)" },

{ "Music", "my_music.sma",
R"(#include <wramx>

// boss music while any cyclops is alive
new bool:g_boss;

public plugin_init()
{
    register_plugin("My Music", "1.0", "me");
    set_task(1.0, "task_check", 0, "", 0, "b");
}

public task_check()
{
    new alive = wr_npc_count("ai_cyclop*") > 0;
    if (alive && !g_boss)
    {
        g_boss = wr_music_play("boss_theme.mp3") != 0;   // mods/music/boss_theme.mp3
        if (g_boss) wr_music_lock(true);
    }
    else if (!alive && g_boss)
    {
        g_boss = false;
        wr_music_lock(false);                          // the level's music again
    }
}
)" },
{ "Time control", "my_time.sma",
R"(#include <wramx>

// T: world at 3x speed, G: world stopped (you keep moving), hold R: rewind
new g_kRewind;
new bool:g_rewinding;

public plugin_init()
{
    register_plugin("My Time", "1.0", "me");
    register_concmd("my_fast", "cmd_fast", -1, "world 3x");
    register_concmd("my_stop", "cmd_stop", -1, "world stopped");
    wr_bind_default("T", "my_fast");
    wr_bind_default("G", "my_stop");
}

public plugin_cfg()
{
    g_kRewind = wr_key_id("R");
    wr_time_record(10);                       // keep 10 s to rewind
}

public cmd_fast(id)
{
    wr_set_timescale(wr_get_timescale() > 1.0 ? 1.0 : 3.0);
    wr_sound_pitch(wr_get_timescale() > 1.0 ? 1.5 : 1.0);   // sounds follow
    return PLUGIN_HANDLED;
}

public cmd_stop(id)
{
    // world 0, you at real time (1.0); 1.0 again ends it
    if (wr_get_timescale() < 0.01) wr_set_timescale(1.0);
    else wr_set_timescale(0.0, 1.0);
    return PLUGIN_HANDLED;
}

public wr_frame(Float:dt)
{
    new bool:down = wr_key_down(g_kRewind) != 0;
    if (down && !g_rewinding) g_rewinding = wr_time_rewind(true, 1.5) != 0;
    else if (!down && g_rewinding) { wr_time_rewind(false); g_rewinding = false; }
}
)" },

{ "New weapon slot", "my_slot.sma",
R"(#include <wramx>

// N: a "weapon" of your own. The shovel is held but hidden, its swing is
// cancelled, and FIRE does what you write in attack().
new bool:g_active;
new Float:g_cool;

public plugin_init()
{
    register_plugin("My Slot", "1.0", "me");
    register_concmd("my_slot", "cmd_slot", -1, "take it out / put it away");
    wr_bind_default("N", "my_slot");
}

public cmd_slot(id)
{
    g_active = !g_active;
    if (g_active) wr_set_weapon(WR_WPN_SHOVEL, 0);
    wr_hide_weapon(g_active);
    return PLUGIN_HANDLED;
}

public wr_weapon_shoot(weapon)
{
    return (g_active && weapon == WR_WPN_SHOVEL) ? PLUGIN_HANDLED : PLUGIN_CONTINUE;
}

public wr_frame(Float:dt)
{
    if (!g_active) return;
    if (wr_get_weapon() != WR_WPN_SHOVEL) { g_active = false; wr_hide_weapon(false); return; }
    if (g_cool > 0.0) g_cool -= dt;
    if (g_cool <= 0.0 && wr_action_down(WR_ACT_FIRE)) { attack(); g_cool = 0.5; }
}

attack()
{
    new target = wr_aim_target();            // what the crosshair is on
    if (target && wr_is_npc(target))
        wr_damage_ent(target, 50.0);
    wr_view_punch(-2.0);
}

// the ammo counter shows something of yours
public wr_hud_update()
{
    if (!g_active) return;
    wr_hud_show("ammo_bar", true);
    wr_hud_text("ammo_bar", "%d", floatround(g_cool * 100.0));
    wr_hud_icon("ammo_bar", "power_qdam_4x4", 0xFF80C0FF);
}
)" },

{ "HUD elements", "my_hud_elements.sma",
R"(#include <wramx>

// the game's own HUD (ui.tpl): hide, recolour, retext its elements.
// Names: health_bar armor_bar ammo_bar money_bar key_bar boss_bar
//        underwater_frame hud_messages blood_pic powerup01..03
public plugin_init()
{
    register_plugin("My HUD", "1.0", "me");
    // the pain overlay: white picture, tinted -- green, and gold with the shield
    wr_set_pain_colors(0xFF20FF20, 0xC0FFC000);
    wr_set_damage_flash(0x2020FF20, 0.15);
}

// after the game updated its HUD, before it is drawn
public wr_hud_update()
{
    wr_hud_show("money_bar", false);
    wr_hud_text_color("health_bar", wr_get_health() < 30.0 ? 0xFFFF4040 : 0xFFFFFFFF);
    wr_hud_show("key_bar", true);             // normally hidden
    wr_hud_text("key_bar", "%d", floatround(get_gametime()) % 100);
}
)" },

{ "View, FOV, ray casts", "my_view.sma",
R"(#include <wramx>

public plugin_init()
{
    register_plugin("My View", "1.0", "me");
    wr_widescreen(true);                      // real aspect ratio, Hor+
    wr_set_base_fov(90.0);                    // what 4:3 shows at 90
    wr_set_physics(WR_PHYS_PITCH_MAX, 179.0); // look straight down
    wr_set_physics(WR_PHYS_PITCH_MIN, 1.0);   // and straight up
}

public plugin_end() { wr_set_base_fov(75.0); wr_reset_physics(); }

// a laser: a line from you to what the game's ray hits
public wr_hud_draw()
{
    new Float:eye[3], Float:aim[3], Float:end[3], Float:hit[3], ent;
    wr_get_camera_origin(eye);
    wr_get_aim_vector(aim);
    vec_mad(eye, aim, 60.0, end);
    eye[1] -= 0.3;
    if (wr_trace_line(eye, end, hit, ent))
        wr_draw_line3d(eye, hit, ent && wr_is_npc(ent) ? 0xFFFF2020 : 0xFF20FF20);
}
)" },
{ "HUD layout", "my_hud_layout.sma",
R"(#include <wramx>

// the game's HUD rearranged: health and armour to the top left,
// the ammo counter bigger. Names: see UI_ELEMENTS.md or "ui_tree" in the console.
public plugin_init()
{
    register_plugin("My HUD Layout", "1.0", "me");
}

public wr_level_start() { set_task(0.2, "task_layout"); }

public task_layout()
{
    // design units of the 4:3 page (1024 x 768 or so); scale about the centre
    wr_hud_move("health_bar", 0.0, -640.0);
    wr_hud_move("armor_bar", 0.0, -640.0);
    wr_hud_move("ammo_bar", -20.0, -20.0, 1.5);
}

public plugin_end() { wr_hud_move_reset(); }

// show where an element is drawn now (moves and widescreen applied)
public wr_hud_draw()
{
    new Float:b[4];
    if (wr_hud_screen_box("ammo_bar", b))
        wr_draw_text_ex(b[0], b[1] - 20.0, 0xFFFFFF00, WR_ALIGN_LEFT, 0.4, WR_FONT_HUGE, "ammo");
}
)" },
{ "Game mode (gamemodes.wrx)", "my_mode.sma",
R"(#include <wramx>
#include <gamemodes>

// a round: kill the enemies sent at you before time runs out.
// gamemodes.wrx runs the rounds, timer, score and HUD; start it with
// gm_start mymode, or the F11 menu.
new g_mode, g_left;

public plugin_init()
{
    register_plugin("My Mode", "1.0", "me");
    g_mode = gm_register("mymode", "MY MODE", "kill them all before time runs out");
    gm_set_rules(g_mode, 3, 60.0, 5.0, GM_LOSE, true);   // 3 rounds of 60 s
}

public gm_round_start(mode, round)
{
    g_left = 0;
    new Float:p[3], Float:me[3], Float:dir[3];
    wr_get_origin(me);
    for (new i = 0; i < 2 + round; i++)
    {
        if (!gm_random_point(p, 8.0, 20.0)) continue;
        vec_sub(me, p, dir);
        new e = wr_spawn_ent("ai_skel_sword", "", p, dir);
        if (e) { wr_npc_set_target(e, wr_player()); g_left++; }
    }
    gm_set_objective("Enemies left: %d", g_left);
}

public wr_npc_death(npc, bool:by_player)
{
    if (gm_current() != g_mode || gm_state() != GM_STATE_ROUND) return;
    gm_score_add(10);
    if (--g_left <= 0) gm_end_round(GM_WIN);
    else gm_set_objective("Enemies left: %d", g_left);
}
)" },

{ "API plugin (natives + forward)", "my_api.sma",
R"(#include <wramx>

// gives other plugins my_api_bonus(amount) and calls my_api_on_bonus(amount)
// in all of them. Users declare:  native my_api_bonus(amount);
new g_fwd;

public plugin_natives()
{
    register_library("my_api");
    register_native("my_api_bonus", "native_bonus");
}

public plugin_init()
{
    register_plugin("My API", "1.0", "me");
    g_fwd = CreateMultiForward("my_api_on_bonus", ET_STOP, FP_CELL);
}

public native_bonus(plugin_id, argc)
{
    new amount = get_param(1), ret;
    ExecuteForward(g_fwd, ret, amount);
    if (ret == PLUGIN_HANDLED) return 0;          // a plugin said no
    wr_set_health(wr_get_health() + float(amount));
    return 1;
}
)" },
};
