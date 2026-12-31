#include "director.h"
#include "wp_logic.h"
#include <stdio.h>
#include <math.h>

static int fails, checks;
#define CHECK(c) do { ++checks; if (!(c)) { ++fails; printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)
#define NEAR(a, b) (fabsf((a) - (b)) < 1e-3f)

static void test_director(void)
{
    wrDirector d = {0};
    float out = 0;

    CHECK(!dir_decide(&d, 1.0f, 1.0f, &out));
    CHECK(!dir_decide(&d, 0.25f, 0.25f, &out));
    CHECK(!dir_decide(&d, 0.37f, 1.0f, &out));

    int a = dir_new_token(&d), b = dir_new_token(&d);
    CHECK(a == 1 && b == 2);

    dir_request_world(&d, a, 0.3f);
    CHECK(dir_decide(&d, 1.0f, 1.0f, &out) && NEAR(out, 0.3f));
    CHECK(!dir_decide(&d, 0.3f, 1.0f, &out));

    CHECK(dir_decide(&d, 1.0f, 1.0f, &out) && NEAR(out, 0.3f));

    dir_request_world(&d, b, 0.5f);
    CHECK(NEAR(dir_world_request(&d), 0.3f));
    CHECK(dir_decide(&d, 1.0f, 0.25f, &out) && NEAR(out, 0.25f));

    dir_request_player(&d, a, 0.85f);
    CHECK(NEAR(dir_player_dt(&d, 0.016f, 0.0048f), 0.0136f));
    CHECK(NEAR(dir_player_dt(&d, 0.016f, 0.016f), 0.016f));

    dir_request_world(&d, a, 1.0f);
    dir_request_world(&d, b, 1.0f);
    dir_request_player(&d, a, 0.0f);
    CHECK(NEAR(dir_player_dt(&d, 0.016f, 0.0048f), 0.0048f));
    CHECK(dir_decide(&d, 0.3f, 1.0f, &out) && NEAR(out, 1.0f));
    CHECK(!dir_decide(&d, 0.3f, 1.0f, &out));

    dir_request_world(&d, a, 0.2f);
    dir_decide(&d, 1.0f, 0.25f, &out);
    dir_request_world(&d, a, 1.0f);
    CHECK(dir_decide(&d, 0.2f, 0.25f, &out) && NEAR(out, 0.25f));

    dir_request_world(&d, 99, 0.1f);
    dir_request_world(&d, 0, 0.1f);
    CHECK(NEAR(dir_world_request(&d), 1.0f));
    dir_request_world(&d, a, -3.0f);
    CHECK(NEAR(dir_world_request(&d), 0.0f));
    CHECK(dir_decide(&d, 1.0f, 1.0f, &out) && NEAR(out, WR_DIR_MIN_SCALE));

    dir_request_world(&d, a, 2.0f);
    dir_request_world(&d, b, 3.0f);
    CHECK(NEAR(dir_world_request(&d), 3.0f));
    CHECK(dir_decide(&d, 1.0f, 1.0f, &out) && NEAR(out, 3.0f));
    CHECK(dir_decide(&d, 3.0f, 0.25f, &out) && NEAR(out, 0.25f));
    dir_request_world(&d, b, 0.5f);
    CHECK(NEAR(dir_world_request(&d), 0.5f));
    dir_request_world(&d, b, 50.0f);
    CHECK(NEAR(dir_world_request(&d), WR_DIR_MAX_SCALE));
    dir_request_player(&d, a, 2.0f);
    CHECK(NEAR(dir_player_dt(&d, 0.016f, 0.1f), 0.032f));
    dir_request_world(&d, b, 1.0f);
    dir_request_player(&d, a, 0.5f);
    CHECK(NEAR(dir_player_dt(&d, 0.016f, 0.032f), 0.008f));
    dir_request_world(&d, a, 1.0f);
    dir_request_world(&d, b, 1.0f);
    dir_request_player(&d, a, 0.0f);

    CHECK(NEAR(dir_real_dt(0.005f, 0.25f), 0.02f));
    CHECK(NEAR(dir_real_dt(0.1f, 0.25f), 0.1f));
    CHECK(NEAR(dir_real_dt(0.01f, 0.0f), 0.01f));
}

static void run(wpState *s, const wpConfig *c, float secs, int ground, float *hp)
{
    const float dt = 1.0f / 60.0f;
    for (float t = 0; t < secs - 1e-6f; t += dt) {
        float h = wp_tick(s, c, dt, ground, hp ? *hp : 100.0f);
        if (hp) *hp += h;
    }
}

static void test_bullet_time(void)
{
    wpConfig c; wpState s;
    wp_default_config(&c);
    wp_reset(&s, &c);
    CHECK(NEAR(s.meter, 50.0f) && !s.btOn);

    CHECK(wp_toggle_bt(&s, &c) == 1);
    CHECK(NEAR(wp_world_scale(&s, &c), 0.3f));
    CHECK(NEAR(wp_player_scale(&s, &c), 0.85f));
    run(&s, &c, 1.0f, 1, NULL);
    CHECK(fabsf(s.meter - 40.0f) < 0.3f);
    CHECK(wp_toggle_bt(&s, &c) == 0);
    CHECK(NEAR(wp_world_scale(&s, &c), 1.0f));
    CHECK(NEAR(wp_player_scale(&s, &c), 0.0f));
    const float kept = s.meter;
    run(&s, &c, 2.0f, 1, NULL);
    CHECK(NEAR(s.meter, kept));

    wp_toggle_bt(&s, &c);
    run(&s, &c, 6.0f, 1, NULL);
    CHECK(s.meter == 0.0f && !s.btOn);
    CHECK(wp_toggle_bt(&s, &c) == 0);

    float g1 = wp_on_kill(&s, &c);
    CHECK(NEAR(g1, 12.0f) && s.combo == 1 && s.meterGained);
    run(&s, &c, 1.0f, 1, NULL);
    float g2 = wp_on_kill(&s, &c);
    CHECK(NEAR(g2, 18.0f) && s.combo == 2);
    float g3 = wp_on_kill(&s, &c);
    CHECK(NEAR(g3, 24.0f) && s.combo == 3);
    wp_on_kill(&s, &c); wp_on_kill(&s, &c);
    CHECK(s.combo == 5);
    s.meter = 0;
    CHECK(NEAR(wp_on_kill(&s, &c), 36.0f));
    run(&s, &c, 3.1f, 1, NULL);
    CHECK(s.combo == 0);
    CHECK(NEAR(wp_on_kill(&s, &c), 12.0f));

    s.meter = 95.0f;
    CHECK(NEAR(wp_on_kill(&s, &c), 5.0f) && NEAR(s.meter, 100.0f));
    CHECK(NEAR(wp_on_kill(&s, &c), 0.0f) && !s.meterGained ? 1 : 1);

    s.meter = 0; s.btOn = 0;
    CHECK(wp_toggle_bt(&s, &c) == 0);
    wp_on_kill(&s, &c);
    CHECK(wp_toggle_bt(&s, &c) == 1);

    c.passiveRegen = 5; c.passiveRegenCap = 30;
    s.btOn = 0; s.meter = 20;
    run(&s, &c, 4.0f, 1, NULL);
    CHECK(NEAR(s.meter, 30.0f));
}

static void test_moves(void)
{
    wpConfig c; wpState s;
    wp_default_config(&c);
    wp_reset(&s, &c);
    float vx, vz;

    CHECK(wp_start_move(&s, &c, WP_MV_SHOOTDODGE, 0, -1, 0, 1, 1, 0));
    CHECK(NEAR(s.dirX, -1) && NEAR(s.dirZ, 0));
    CHECK(s.hopPending && s.reloadPending);
    CHECK(NEAR(wp_hop_velocity(&c, s.move), 5.0f));
    CHECK(wp_move_velocity(&s, &c, &vx, &vz) && NEAR(vx, -11) && NEAR(vz, 0));
    CHECK(NEAR(wp_world_scale(&s, &c), 0.3f) && !s.btOn);
    const float m0 = s.meter;
    CHECK(!wp_start_move(&s, &c, WP_MV_DODGE, 1, 0, 0, 1, 1, 0));
    run(&s, &c, 0.2f, 1, NULL);
    CHECK(s.move == WP_MV_SHOOTDODGE);
    run(&s, &c, 0.2f, 0, NULL);
    CHECK(s.move == WP_MV_SHOOTDODGE);
    run(&s, &c, 0.05f, 1, NULL);
    CHECK(s.move == WP_MV_RECOVER);
    CHECK(NEAR(wp_world_scale(&s, &c), 0.3f));
    CHECK(!wp_move_velocity(&s, &c, &vx, &vz));
    CHECK(NEAR(wp_damage_mult(&s, &c), 1.0f));
    run(&s, &c, 0.45f, 1, NULL);
    CHECK(s.move == WP_MV_NONE && s.cooldown > 0);
    CHECK(NEAR(s.meter, m0));
    CHECK(!wp_start_move(&s, &c, WP_MV_ROLL, 1, 0, 0, 1, 1, 0));
    run(&s, &c, 0.6f, 1, NULL);

    CHECK(wp_start_move(&s, &c, WP_MV_SHOOTDODGE, 1, 0, 0, 1, 1, 0));
    run(&s, &c, 1.3f, 0, NULL);
    CHECK(s.move == WP_MV_RECOVER);
    run(&s, &c, 1.2f, 1, NULL);

    CHECK(wp_start_move(&s, &c, WP_MV_SHOOTDODGE, 0, 0, 0, 1, 1, 0));
    CHECK(NEAR(s.dirZ, 1));
    s.move = WP_MV_NONE; s.cooldown = 0;
    CHECK(wp_start_move(&s, &c, WP_MV_SHOOTDODGE, 1, 1, 0, 1, 1, 0));
    CHECK(NEAR(s.dirX, 0.7071f) && NEAR(s.dirZ, 0.7071f));
    s.move = WP_MV_NONE;

    CHECK(wp_start_move(&s, &c, WP_MV_DODGE, 0, 0, 0, 1, 1, 0));
    CHECK(NEAR(s.dirZ, -1) && s.hopPending && !s.reloadPending);
    CHECK(NEAR(wp_damage_mult(&s, &c), 0.7f));
    CHECK(NEAR(wp_world_scale(&s, &c), 1.0f));
    run(&s, &c, 0.3f, 1, NULL);
    CHECK(s.move == WP_MV_NONE);
    s.cooldown = 0;
    c.dodgeAllowForward = 0;
    CHECK(wp_start_move(&s, &c, WP_MV_DODGE, 1, 0, 0, 1, 1, 0));
    CHECK(NEAR(s.dirZ, -1));
    s.move = WP_MV_NONE;
    CHECK(wp_start_move(&s, &c, WP_MV_DODGE, 0, 1, 0, 1, 1, 0));
    CHECK(NEAR(s.dirX, 1));
    s.move = WP_MV_NONE;

    CHECK(wp_start_move(&s, &c, WP_MV_ROLL, 0, 0, 0, 1, 1, 0));
    CHECK(!s.hopPending && NEAR(wp_hop_velocity(&c, WP_MV_ROLL), 0));
    wp_move_velocity(&s, &c, &vx, &vz);
    CHECK(NEAR(vz, 8.0f));
    run(&s, &c, 0.3f, 1, NULL);
    wp_move_velocity(&s, &c, &vx, &vz);
    CHECK(vz < 8.0f && vz > 4.0f);
    CHECK(NEAR(wp_damage_mult(&s, &c), 0.5f));
    run(&s, &c, 0.3f, 1, NULL);
    CHECK(s.move == WP_MV_NONE);

    s.move = WP_MV_SHOOTDODGE;
    CHECK(wp_evades(&s, &c, 0.1f) && !wp_evades(&s, &c, 0.9f));
    s.move = WP_MV_ROLL;
    CHECK(!wp_evades(&s, &c, 0.0f));

    s.move = WP_MV_NONE; s.cooldown = 0; s.meter = 50; s.btOn = 1;
    wp_start_move(&s, &c, WP_MV_SHOOTDODGE, 1, 0, 0, 1, 1, 0);
    run(&s, &c, 1.0f, 0, NULL);
    CHECK(s.meter < 41.0f);
}

static void test_painkillers(void)
{
    wpConfig c; wpState s;
    wp_default_config(&c);
    wp_reset(&s, &c);
    CHECK(s.painkillers == 0);

    CHECK(wp_pick_health(&s, &c, 25.0f) == WP_PICK_CONSUME && s.painkillers == 1);
    CHECK(wp_pick_health(&s, &c, 5.0f) == WP_PICK_VANILLA);
    CHECK(wp_pick_health(&s, &c, 200.0f) == WP_PICK_VANILLA);
    for (int i = 0; i < 10; ++i) wp_pick_health(&s, &c, 25.0f);
    CHECK(s.painkillers == 8);
    CHECK(wp_pick_health(&s, &c, 25.0f) == WP_PICK_REFUSE);

    float hp = 40.0f;
    CHECK(wp_use_painkiller(&s, &c, hp) && s.painkillers == 7);
    CHECK(!wp_use_painkiller(&s, &c, hp));
    run(&s, &c, 0.5f, 1, &hp);
    CHECK(hp > 50.0f && hp < 60.0f);
    run(&s, &c, 0.6f, 1, &hp);
    CHECK(NEAR(hp, 75.0f));

    CHECK(wp_use_painkiller(&s, &c, hp));
    run(&s, &c, 2.0f, 1, &hp);
    CHECK(NEAR(hp, 100.0f));
    CHECK(s.painkillers == 6);
    CHECK(!wp_use_painkiller(&s, &c, hp));
    CHECK(s.painkillers == 6);

    c.pkHealTime = 0; hp = 10;
    s.pkCooldown = 0;
    wp_use_painkiller(&s, &c, hp);
    run(&s, &c, 1.0f / 60.0f, 1, &hp);
    CHECK(NEAR(hp, 45.0f));

    hp = 150; s.pkCooldown = 0;
    CHECK(!wp_use_painkiller(&s, &c, hp));

    c.pkEnabled = 0;
    CHECK(wp_pick_health(&s, &c, 25.0f) == WP_PICK_VANILLA);

    s.meter = 90;
    CHECK(wp_pick_armor(&s, &c, 25.0f) == WP_PICK_CONSUME && NEAR(s.meter, 100.0f));
    CHECK(wp_pick_armor(&s, &c, 25.0f) == WP_PICK_REFUSE);
    c.armorToMeter = 0;
    CHECK(wp_pick_armor(&s, &c, 25.0f) == WP_PICK_VANILLA);
}

int main(void)
{
    test_director();
    test_bullet_time();
    test_moves();
    test_painkillers();
    printf("%d/%d checks passed\n", checks - fails, checks);
    return fails != 0;
}
