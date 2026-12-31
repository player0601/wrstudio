#include <wramx>

new g_fwdHit;
new g_total;

public plugin_natives()
{
    register_library("st_api");
    register_native("st_add", "native_add");
    register_native("st_greet", "native_greet");
    register_native("st_fill", "native_fill");
    register_native("st_bump", "native_bump");
    register_native("st_fmt", "native_fmt");
}

public plugin_init()
{
    register_plugin("Self Test API", "1.0", "WRAMX");
    g_fwdHit = CreateMultiForward("st_on_hit", ET_CONTINUE, FP_CELL, FP_STRING, FP_FLOAT);
}

public native_add(plugin_id, argc) { g_total += get_param(1) + get_param(2); return get_param(1) + get_param(2); }
public native_greet(plugin_id, argc)
{
    new who[32], out[48];
    get_string(1, who, charsmax(who));
    formatex(out, charsmax(out), "hi %s", who);
    set_string(2, out, get_param(3));
    return strlen(out);
}
public native_fill(plugin_id, argc)
{
    new tmp[8], n = get_param(2);
    for (new i = 0; i < n && i < 8; i++) tmp[i] = i * i;
    set_array(1, tmp, n);
    return n;
}
public native_bump(plugin_id, argc) { set_param_byref(1, get_param_byref(1) + 10); return 1; }
public native_fmt(plugin_id, argc)
{
    new buf[64];
    vdformat(buf, charsmax(buf), 3, 4);
    set_string(1, buf, get_param(2));
    return 1;
}

public st_fire(v)
{
    new ret;
    ExecuteForward(g_fwdHit, ret, v, "boom", 2.5);
    return ret;
}
public st_total() { return g_total; }
public st_callme(a, b) { return a * 100 + b; }
