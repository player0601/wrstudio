#include <wramx>
#include <nvault>
#include <regex>
#include <json>

native st_add(a, b);
native st_greet(const who[], out[], len);
native st_fill(arr[], n);
native st_bump(&v);
native st_fmt(out[], len, const fmt[], any:...);

new g_pValue, g_pInits, g_pBlockKick, g_pDoubleNpcDamage;
new g_cmdArgs[64], g_cmdCount, g_cmdNum;
new g_taskRuns, g_repeatRuns, g_paramOk;
new g_loaded = -1;
new g_deaths, g_lastDeathByPlayer;
new g_fires, g_lastFireWeapon = -1;
new g_frames;

public plugin_init()
{
    register_plugin("Self Test", "1.0", "WRAMX");
    g_pValue = register_cvar("st_value", "5", FCVAR_ARCHIVE, 0.0, "a test value");
    g_pInits = register_cvar("st_inits", "0");
    set_pcvar_num(g_pInits, get_pcvar_num(g_pInits) + 1);
    g_pBlockKick = register_cvar("st_block_kick", "0");
    g_pDoubleNpcDamage = register_cvar("st_double_npc_damage", "0");
    register_concmd("st_cmd", "cmd_st", -1, "self-test command");
}

public cmd_st(id)
{
    g_cmdCount++;
    read_args(g_cmdArgs, charsmax(g_cmdArgs));
    g_cmdNum = read_argv_int(2);
    return PLUGIN_HANDLED;
}

public t_strings()
{
    new buf[64], ok = 1;
    format(buf, charsmax(buf), "%d-%s-%.2f-%x-%c", 42, "ab", 1.5, 255, 'Z');
    if (!equal(buf, "42-ab-1.50-ff-Z")) { server_print("format gave [%s]", buf); ok = 0; }
    if (strlen(buf) != 15) ok = 0;
    new small[5];
    copy(small, charsmax(small), "truncated");
    if (!equal(small, "trun")) ok = 0;
    if (contain("hello world", "wor") != 6 || containi("HELLO", "ell") != 1 || contain("a", "b") != -1) ok = 0;
    if (!equali("MiNo", "mino") || equal("a", "b")) ok = 0;
    if (str_to_num("123") != 123 || str_to_float("2.5") != 2.5) ok = 0;
    new r[32] = "a-b-c";
    if (replace_all(r, charsmax(r), "-", "+") != 2 || !equal(r, "a+b+c")) ok = 0;
    new up[8] = "abc";
    strtoupper(up);
    if (!equal(up, "ABC")) ok = 0;
    new t[16] = "  pad  ";
    trim(t);
    if (!equal(t, "pad")) ok = 0;
    new l[8], rr[8];
    strbreak("one two", l, charsmax(l), rr, charsmax(rr));
    if (!equal(l, "one") || !equal(rr, "two")) ok = 0;
    new n = random_num(3, 5);
    if (n < 3 || n > 5) ok = 0;
    return ok;
}

public t_cvar_is(v) { return get_pcvar_num(g_pValue) == v && get_cvar_num("st_value") == v; }
public t_inits() { return get_pcvar_num(g_pInits); }
public t_cmd_ok() { return g_cmdCount == 1 && equal(g_cmdArgs, "hello 7") && g_cmdNum == 7; }

public t_task_start()
{
    g_taskRuns = 0;
    g_repeatRuns = 0;
    set_task(0.5, "task_once", 11);
    set_task(0.2, "task_repeat", 12, "", 0, "a", 3);
    new data[3] = {7, 8, 9};
    set_task(0.1, "task_param", 13, data, sizeof data);
    set_task(5.0, "task_never", 14);
    return 1;
}
public task_once(id) { if (id == 11) g_taskRuns++; }
public task_repeat(id) { g_repeatRuns++; }
public task_param(const data[], id) { g_paramOk = (id == 13 && data[0] == 7 && data[2] == 9); }
public task_never(id) { g_taskRuns += 100; }
public t_tasks_result() { return g_taskRuns == 1 && g_repeatRuns == 3 && g_paramOk && task_exists(14) && remove_task(14) == 1 && !task_exists(14); }

public t_slowmo(on) { wr_set_timescale(on ? 0.5 : 1.0, on ? 0.9 : 0.0); return 1; }

public wr_save() { wr_data_set_num("answer", 42); wr_data_set_str("who", "will"); }
public wr_load()
{
    new who[8];
    wr_data_get_str("who", who, charsmax(who));
    g_loaded = equal(who, "will") ? wr_data_get_num("answer", -1) : -2;
}
public t_loaded() { return g_loaded; }

public wr_npc_death(npc, bool:by_player) { g_deaths++; g_lastDeathByPlayer = by_player; }
public t_deaths() { return g_deaths * 10 + g_lastDeathByPlayer; }

public wr_npc_damage(npc, Float:damage, attacker, type)
{
    if (get_pcvar_num(g_pDoubleNpcDamage))
        wr_set_damage(damage * 2.0);
    return PLUGIN_CONTINUE;
}

public wr_weapon_fire(weapon)
{
    g_fires++;
    g_lastFireWeapon = weapon;
    return get_pcvar_num(g_pBlockKick) ? PLUGIN_HANDLED : PLUGIN_CONTINUE;
}
public t_fires() { return g_fires * 100 + g_lastFireWeapon; }

public wr_frame(Float:dt) { g_frames++; }

new g_shots, g_shotWeapon = -1, Float:g_shotO[3], Float:g_shotD[3], g_spawned = -1;
public wr_weapon_shoot(weapon)
{
    g_shots++;
    g_shotWeapon = weapon;
    wr_get_shot(g_shotO, g_shotD);
    g_spawned = wr_spawn_projectile("sfx_bsk_bullet", "pwp_svl_item", g_shotO, g_shotD, 40.0, 30.0);
    return weapon == WR_WPN_SHOVEL ? PLUGIN_HANDLED : PLUGIN_CONTINUE;
}
public t_shot() { return g_shots * 1000 + g_shotWeapon * 100 + floatround(g_shotO[1]) * 10 + floatround(g_shotD[2]); }
public t_spawned() { return g_spawned; }
public t_dir_y100() { return floatround(g_shotD[1] * 100.0); }
public t_frames() { return g_frames; }

public t_ents(dummy)
{
    new e = 0, minos = 0, all = 0, cls[32];
    while ((e = find_ent_by_class(e, "ai_mino*"))) minos++;
    while ((e = find_ent_by_class(e, ""))) all++;
    e = find_ent_by_class(0, "ai_cyclop");
    wr_ent_classname(e, cls, charsmax(cls));
    return minos * 100 + all * 10 + (equal(cls, "ai_cyclop") && wr_is_npc(e) && wr_npc_count("ai_mino*") == 2 ? 1 : 0);
}

public t_npc_ctl(dummy)
{
    new e = find_ent_by_class(0, "ai_cyclop");
    wr_npc_freeze(e, true);
    new ok = wr_npc_frozen(e);
    wr_npc_freeze(e, false);
    ok = ok && !wr_npc_frozen(e);
    wr_npc_set_speed(e, 1.75);
    ok = ok && wr_npc_get_speed(e) == 1.75;
    wr_set_ent_health(e, 33.0);
    ok = ok && wr_get_ent_health(e) == 33.0;
    ok = ok && !is_valid_ent(12345) && !wr_npc_alive(12345);
    return ok;
}

public t_weapon(dummy)
{
    new ok = wr_get_weapon() == WR_WPN_COLT;
    wr_set_weapon_clip(WR_WPN_COLT, 2);
    wr_set_weapon_ammo(WR_WPN_COLT, 20.0);
    ok = ok && wr_reload_weapon(WR_WPN_COLT) && wr_get_weapon_clip(WR_WPN_COLT) == 12;
    wr_set_weapon_prop(WR_WPN_COLT, WPROP_DAMAGE, 77.0);
    ok = ok && wr_get_weapon_prop(WR_WPN_COLT, WPROP_DAMAGE) == 77.0;
    ok = ok && wr_get_projectile_speed(WR_WPN_BAZOOKA) == 50.0;
    wr_set_projectile_speed(WR_WPN_BAZOOKA, 80.0);
    ok = ok && wr_get_projectile_speed(WR_WPN_BAZOOKA) == 80.0;
    return ok;
}

public t_player(dummy)
{
    new ok = 1;
    wr_set_health(64.0);
    ok = ok && wr_get_health() == 64.0;
    new Float:v[3] = {1.0, 2.0, 3.0};
    wr_set_velocity(v);
    new Float:w[3];
    wr_get_velocity(w);
    ok = ok && w[1] == 2.0;
    wr_force_jump(12.0);
    wr_get_velocity(w);
    ok = ok && w[1] == 12.0 && wr_is_jumping();
    wr_set_godmode(true);
    ok = ok && wr_get_godmode() && (wr_get_player_flags() & WR_FL_GOD);
    wr_set_godmode(false);
    new Float:t;
    wr_set_powerup(WR_POWERUP_QUAD, WR_POWERUP_OWNED, 12.0);
    ok = ok && wr_get_powerup(WR_POWERUP_QUAD, t) == WR_POWERUP_OWNED && t == 12.0;
    wr_set_powerup(WR_POWERUP_QUAD, 0, 0.0);
    return ok;
}

public t_punch(dummy)
{
    wr_view_punch(-10.0, 0.0);
    return 1;
}

new g_oobLine, g_deepLine;
public t_oob(i)
{
    new a[4];
    g_oobLine = __line; return a[i];
}
public t_deep(i) { g_deepLine = __line; return t_oob(i) + 1; }
public t_oob_line() { return g_oobLine; }
public t_deep_line() { return g_deepLine; }

public t_files()
{
    new ok = 1, buf[64], n;
    delete_file("data/st/test.txt");
    ok = ok && write_file("data/st/test.txt", "first") && write_file("data/st/test.txt", "second");
    ok = ok && file_exists("data/st/test.txt") && dir_exists("data/st");
    ok = ok && read_file("data/st/test.txt", 1, buf, charsmax(buf), n) == 2 && equal(buf, "second") && n == 6;
    ok = ok && write_file("data/st/test.txt", "SECOND", 1);
    read_file("data/st/test.txt", 1, buf, charsmax(buf), n);
    ok = ok && equal(buf, "SECOND");
    new f = fopen("data/st/test.txt", "r");
    ok = ok && f != 0;
    new lines = 0;
    while (f && !feof(f) && fgets(f, buf, charsmax(buf))) lines++;
    if (f) fclose(f);
    ok = ok && lines == 2;
    f = fopen("data/st/p.txt", "w");
    fprintf(f, "%d-%s", 7, "x");
    fclose(f);
    f = fopen("data/st/p.txt", "r");
    fgets(f, buf, charsmax(buf));
    fclose(f);
    ok = ok && equal(buf, "7-x");
    ok = ok && !write_file("../escape.txt", "no") && !write_file("C:/escape.txt", "no")
            && !write_file("data/../../escape.txt", "no") && !fopen("/etc/x", "r");
    return ok;
}

public t_vectors()
{
    new Float:a[3] = {3.0, 0.0, 4.0}, Float:b[3], Float:c[3];
    new ok = vec_length(a) == 5.0;
    vec_normalize(a, b);
    ok = ok && b[0] == 0.6 && b[2] == 0.8;
    new Float:x[3] = {1.0, 0.0, 0.0}, Float:y[3] = {0.0, 1.0, 0.0};
    vec_cross(x, y, c);
    ok = ok && c[2] == 1.0 && vec_dot(x, y) == 0.0;
    vec_mad(x, y, 2.0, c);
    ok = ok && c[0] == 1.0 && c[1] == 2.0 && vec_distance(x, y) > 1.41 && vec_distance(x, y) < 1.42;
    return ok;
}

public t_phys_set(Float:g) { wr_set_physics(WR_PHYS_GRAVITY, g); wr_set_physics(WR_PHYS_JUMP_SPEED, 14.0); return floatround(wr_get_physics(WR_PHYS_GRAVITY)); }
public t_phys_reset() { wr_reset_physics(); return floatround(wr_get_physics(WR_PHYS_GRAVITY)) * 100 + floatround(wr_get_physics(WR_PHYS_JUMP_SPEED)); }
public t_spawn_none()
{
    new Float:o[3], Float:d[3] = {0.0, 0.0, 1.0};
    return wr_spawn_ent("ai_mino", "", o, d);
}

public t_anim(ent)
{
    return wr_anim_count(ent) * 100 + wr_anim_find(ent, "JUMP") * 10 + (wr_anim_set(ent, 1) ? 1 : 0);
}

public t_dom()
{
    new name[32], Float:a[3], Float:b[3], key[16], label[32], Float:x, Float:z;
    new r = 0;
    if (wr_dom_kinds() == 11) r += 1;
    if (wr_dom_kind(5, key, charsmax(key), label, charsmax(label)) && equal(key, "dom_act")) r += 10;
    if (wr_dom_count(5) == 2) r += 100;
    if (wr_dom_info(5, 1, name, charsmax(name), a, b) == (WR_DOM_EXISTS | WR_DOM_INSIDE) && equal(name, "&dom_act_door")
        && a[0] == 1.0 && b[2] == 6.0) r += 1000;
    if (wr_dom_point(5, 1, 2, x, z) == 3 && x == 4.0 && z == 5.0) r += 10000;
    if (!wr_dom_info(5, 7, name, charsmax(name), a, b) && !wr_dom_count(9)) r += 100000;
    return r;
}

public t_w2s()
{
    new Float:p[3] = {1.0, 2.0, 10.0}, Float:x, Float:y;
    if (!wr_world_to_screen(p, x, y)) return -1;
    new Float:q[3] = {0.0, 0.0, -5.0}, Float:qx, Float:qy;
    return floatround(x) * 1000 + floatround(y) + (wr_world_to_screen(q, qx, qy) ? 5000000 : 0);
}

public t_parse()
{
    new a[16], b[16], c[16];
    new n = parse("ai_rat  TROT \"rat squeak\"", a, charsmax(a), b, charsmax(b), c, charsmax(c));
    return n == 3 && equal(a, "ai_rat") && equal(b, "TROT") && equal(c, "rat squeak");
}

public t_gameplay() { return wr_gameplay_active(); }

new g_dmgSrc = -1;
public wr_player_damage(Float:damage, type) { g_dmgSrc = wr_get_damage_source(); return PLUGIN_CONTINUE; }
public t_dmgsrc() { return g_dmgSrc; }

public t_arrays()
{
    new Array:a = ArrayCreate(8);
    if (ArrayPushString(a, "alpha") != 0) return -1;
    ArrayPushString(a, "charlie");
    ArrayPushString(a, "bravo-long-string");
    new s[16];
    ArrayGetString(a, 2, s, charsmax(s));
    if (!equal(s, "bravo-l")) return -2;
    if (ArrayFindString(a, "charlie") != 1 || ArrayFindString(a, "zulu") != -1) return -3;
    ArraySort(a, "cmp_str");
    ArrayGetString(a, 0, s, charsmax(s));
    if (!equal(s, "alpha")) return -4;
    ArrayGetString(a, 1, s, charsmax(s));
    if (!equal(s, "bravo-l")) return -5;
    ArrayDeleteItem(a, 0);
    if (ArraySize(a) != 2) return -6;
    ArrayDestroy(a);
    if (a != Invalid_Array) return -7;
    new Array:n = ArrayCreate();
    for (new i = 0; i < 10; i++) ArrayPushCell(n, (i * 7) % 10);
    ArraySortEx(n, "cmp_num");
    for (new i = 0; i < 10; i++) if (ArrayGetCell(n, i) != i) return -8;
    ArrayInsertCellBefore(n, 0, 99);
    if (ArrayGetCell(n, 0) != 99 || ArrayFindValue(n, 5) != 6) return -9;
    ArrayDestroy(n);
    return 1;
}
public cmp_str(Array:array, item1, item2, const data[], size)
{
    new a[16], b[16];
    ArrayGetString(array, item1, a, charsmax(a));
    ArrayGetString(array, item2, b, charsmax(b));
    return strcmp(a, b);
}
public cmp_num(Array:array, elem1, elem2, const data[], size) { return elem1 - elem2; }

public t_tries()
{
    new Trie:t = TrieCreate();
    TrieSetCell(t, "hp", 100);
    TrieSetString(t, "name", "will");
    new arr[3] = {1, 2, 3};
    TrieSetArray(t, "pos", arr, 3);
    if (TrieSetCell(t, "hp", 5, false)) return -1;
    new v, s[16], out[3], size;
    if (!TrieGetCell(t, "hp", v) || v != 100) return -2;
    if (!TrieGetString(t, "name", s, charsmax(s)) || !equal(s, "will")) return -3;
    if (!TrieGetArray(t, "pos", out, 3, size) || size != 3 || out[2] != 3) return -4;
    if (TrieGetCell(t, "name", v)) return -5;
    new Snapshot:sn = TrieSnapshotCreate(t);
    if (TrieSnapshotLength(sn) != 3) return -6;
    TrieSnapshotGetKey(sn, 0, s, charsmax(s));
    if (!equal(s, "hp")) return -7;
    TrieSnapshotDestroy(sn);
    TrieDeleteKey(t, "hp");
    if (TrieKeyExists(t, "hp") || TrieGetSize(t) != 2) return -8;
    TrieDestroy(t);
    return 1;
}

public t_packs()
{
    new DataPack:p = CreateDataPack();
    WritePackCell(p, 7);
    WritePackString(p, "seven");
    WritePackFloat(p, 7.5);
    ResetPack(p);
    new s[16];
    if (ReadPackCell(p) != 7) return -1;
    ReadPackString(p, s, charsmax(s));
    if (!equal(s, "seven")) return -2;
    if (ReadPackFloat(p) != 7.5 || !IsPackEnded(p)) return -3;
    DestroyDataPack(p);
    new Stack:k = CreateStack(8);
    PushStackCell(k, 1);
    PushStackString(k, "top");
    new w;
    if (!PopStackString(k, s, charsmax(s), w) || !equal(s, "top") || w != 3) return -4;
    new c;
    if (!PopStackCell(k, c) || c != 1 || !IsStackEmpty(k)) return -5;
    DestroyStack(k);
    return 1;
}

new g_hitV, g_hitS[8], Float:g_hitF;
public st_on_hit(v, const s[], Float:f) { g_hitV = v; copy(g_hitS, charsmax(g_hitS), s); g_hitF = f; return v + 1; }
public t_plugins_api()
{
    if (!LibraryExists("st_api")) return -1;
    if (st_add(2, 3) != 5) return -2;
    new out[32];
    if (st_greet("rock", out, charsmax(out)) != 7 || !equal(out, "hi rock")) return -3;
    new arr[4];
    st_fill(arr, 4);
    if (arr[3] != 9) return -4;
    new v = 5;
    st_bump(v);
    if (v != 15) return -5;
    st_fmt(out, charsmax(out), "%d-%s", 42, "x");
    if (!equal(out, "42-x")) return -6;
    if (callfunc_begin("st_fire", "st_api.wrx") != 1) return -7;
    callfunc_push_int(41);
    new r = callfunc_end();
    if (r != 42 || g_hitV != 41 || !equal(g_hitS, "boom") || g_hitF != 2.5) return -8;
    new id = find_plugin_byfile("st_api.wrx");
    if (id < 0) return -9;
    new f = CreateOneForward(id, "st_callme", FP_CELL, FP_CELL);
    new ret;
    if (!ExecuteForward(f, ret, 3, 4) || ret != 304) return -10;
    DestroyForward(f);
    if (callfunc_begin("nope", "st_api.wrx") != -2 || callfunc_begin("x", "missing.wrx") != -1) return -11;
    new fname[32];
    if (get_plugin(id, fname, charsmax(fname)) != id || !equal(fname, "st_api.wrx")) return -12;
    if (get_func_id("st_callme", id) < 0) return -13;
    return 1;
}

new g_hookOld[16], g_hookNew[16], g_hookCalls, g_bound;
public t_cvar_hook_start()
{
    new c = register_cvar("st_hooked", "1");
    hook_cvar_change(c, "on_hooked");
    bind_pcvar_num(c, g_bound);
    set_pcvar_num(c, 7);
    return g_bound == 1;
}
public on_hooked(pcvar, const old_value[], const new_value[])
{
    g_hookCalls++;
    copy(g_hookOld, charsmax(g_hookOld), old_value);
    copy(g_hookNew, charsmax(g_hookNew), new_value);
}
public t_cvar_hook_result() { return g_hookCalls == 1 && equal(g_hookOld, "1") && equal(g_hookNew, "7") && g_bound == 7; }

public t_vault()
{
    new v = nvault_open("selftest");
    if (v == INVALID_HANDLE) return -1;
    nvault_set(v, "score", "1234");
    nvault_pset(v, "name", "will rock");
    nvault_set(v, "ratio", "0.5");
    if (nvault_get(v, "score") != 1234) return -2;
    new s[32];
    nvault_get(v, "name", s, charsmax(s));
    if (!equal(s, "will rock")) return -3;
    new Float:f;
    nvault_get(v, "ratio", f);
    if (f != 0.5) return -4;
    new ts;
    if (!nvault_lookup(v, "score", s, charsmax(s), ts) || ts <= 0) return -5;
    if (nvault_prune(v, 0, get_systime() + 10) != 2) return -6;
    if (nvault_get(v, "score") != 0) return -7;
    nvault_close(v);
    v = nvault_open("selftest");
    nvault_get(v, "name", s, charsmax(s));
    nvault_close(v);
    return equal(s, "will rock") ? 1 : -8;
}

public t_regex()
{
    new ret, err[64];
    new Regex:r = regex_match("weapon_crossbow 42", "([a-z]+)_([a-z]+) (\\d+)", ret, err, charsmax(err));
    if (r <= REGEX_NO_MATCH) return -1;
    new s[32];
    regex_substr(r, 2, s, charsmax(s));
    if (!equal(s, "crossbow")) return -2;
    regex_substr(r, 3, s, charsmax(s));
    if (!equal(s, "42")) return -3;
    regex_free(r);
    if (regex_match_simple("HELLO", "hello", "i") <= 0) return -4;
    if (regex_match_simple("abc", "(") != _:REGEX_PATTERN_FAIL) return -5;
    new Regex:c = regex_compile("o+");
    new t[32] = "foo boo";
    if (regex_replace(c, t, charsmax(t), "0") != 2 || !equal(t, "f0 b0")) return -6;
    regex_free(c);
    return 1;
}

public t_json()
{
    new JSON:j = json_parse("{ \"name\": \"Will\", // the hero\n \"hp\": 100, \"pos\": [1.5, 2, 3], \"sub\": { \"x\": true } }", false, true);
    if (j == Invalid_JSON) return -1;
    new s[64];
    json_object_get_string(j, "name", s, charsmax(s));
    if (!equal(s, "Will")) return -2;
    if (json_object_get_number(j, "hp") != 100) return -3;
    if (!json_object_get_bool(j, "sub.x", true)) return -4;
    new JSON:pos = json_object_get_value(j, "pos");
    if (json_array_get_count(pos) != 3 || json_array_get_real(pos, 0) != 1.5) return -5;
    json_array_append_string(pos, "four");
    json_free(pos);
    json_object_set_number(j, "sub.y", 7, true);
    json_object_remove(j, "hp");
    json_serial_to_string(j, s, charsmax(s));
    if (!equal(s, "{\"name\":\"Will\",\"pos\":[1.5,2,3,\"four\"],\"sub\":{\"x\":true,\"y\":7}}")) return -6;
    if (!json_serial_to_file(j, "data/st.json", true)) return -7;
    new JSON:k = json_parse("data/st.json", true);
    if (!json_equals(j, k)) return -8;
    json_free(k);
    json_free(j);
    return 1;
}

public t_lang()
{
    if (!write_file("data/lang/st.txt", "[en]") || !write_file("data/lang/st.txt", "GREET = Hello %s, %d gold^n") ||
        !write_file("data/lang/st.txt", "[de]") || !write_file("data/lang/st.txt", "GREET = Hallo %s, %d Gold"))
        return -1;
    if (!register_dictionary("st.txt")) return -2;
    new s[64];
    formatex(s, charsmax(s), "[%L]", LANG_SERVER, "GREET", "Will", 5);
    if (!equal(s, "[Hello Will, 5 gold\n]")) return -3;
    set_cvar_string("amx_language", "de");
    formatex(s, charsmax(s), "%L", LANG_SERVER, "GREET", "Will", 5);
    set_cvar_string("amx_language", "en");
    if (!equal(s, "Hallo Will, 5 Gold")) return -4;
    formatex(s, charsmax(s), "%L", LANG_SERVER, "NOPE");
    return equal(s, "ML_NOTFOUND: NOPE") ? 1 : -5;
}

stock my_fmt(out[], len, const fmt[], any:...) { return vformat(out, len, fmt, 4); }
new g_vfTitle[2][16] = { "zero", "one" };
public t_vformat()
{
    new s[48], n = 7;
    my_fmt(s, charsmax(s), "%d-%s-%s", n, "ab", g_vfTitle[1]);
    return equal(s, "7-ab-one");
}
