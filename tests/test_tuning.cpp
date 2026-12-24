#include "core/tuning.hpp"

#include <initializer_list>
#include <string>

#include <doctest/doctest.h>

#include "core/bomb_model.hpp"

using namespace wof;

TEST_CASE("The tuning file round-trips every value exactly") {
    Tuning t;
    t.camera.lead_u = 37.25f;
    t.camera.lead_ease = 0.3f;
    t.rules.flight.ceiling_u = 543.25f;
    t.rules.scale.u_per_mph = 0.7f;
    t.rules.edge.countdown_s = 7.5f;
    t.ground.field_max_u = 599;
    t.ground.weights[2] = 7;
    t.rules.rederive(); // the planes follow the base and the scale, as loading does
    const std::string text = to_tuning(t);
    Tuning back;
    std::string errors;
    CHECK(from_tuning(text, back, errors));
    CHECK(errors.empty());
    CHECK(back == t);
}

TEST_CASE("The default tuning file reads back as the defaults") {
    Tuning back;
    back.camera.lead_u = 1.0f;
    std::string errors;
    CHECK(from_tuning(to_tuning(Tuning{}), back, errors));
    CHECK(back == Tuning{});
}

TEST_CASE("Keys a tuning text leaves out keep their values") {
    Tuning t;
    t.rules.flight.turn_rate_deg_s = 55.0f;
    std::string errors;
    CHECK(from_tuning("# only the camera\ncamera.lead_u = 12\n", t, errors));
    CHECK(t.camera.lead_u == doctest::Approx(12.0f));
    CHECK(t.rules.flight.turn_rate_deg_s == doctest::Approx(55.0f));
}

TEST_CASE("Unknown keys, bad values and bad lines are reported by line") {
    Tuning t;
    std::string errors;
    CHECK_FALSE(from_tuning("camera.lead_u = 20\n"
                            "camera.nope = 3\n"
                            "flight.gravity = fast\n"
                            "ground.block_u = 1.5\n"
                            "just words\n",
                            t, errors));
    CHECK(t.camera.lead_u == doctest::Approx(20.0f));
    CHECK(t.rules.flight.gravity == doctest::Approx(90.0f)); // unchanged
    CHECK(t.ground.block_u == 2048);
    CHECK(errors.find("line 2: unknown key camera.nope") != std::string::npos);
    CHECK(errors.find("line 3: flight.gravity: not a number") != std::string::npos);
    CHECK(errors.find("line 4: ground.block_u: not a whole number") != std::string::npos);
    CHECK(errors.find("line 5: expected key = value") != std::string::npos);
}

TEST_CASE("Out-of-range values are clamped and reported") {
    Tuning t;
    std::string errors;
    CHECK_FALSE(from_tuning("camera.lead_u = -5\nground.road_skip_pct = 400\n", t, errors));
    CHECK(t.camera.lead_u == doctest::Approx(0.0f));
    CHECK(t.ground.road_skip_pct == 100);
    CHECK(errors.find("line 1: camera.lead_u: clamped to 0") != std::string::npos);
    CHECK(errors.find("line 2: ground.road_skip_pct: clamped to 100") != std::string::npos);
}

TEST_CASE("Ground values that don't fit together are fixed and reported") {
    Tuning t;
    std::string errors;
    CHECK_FALSE(from_tuning("ground.field_min_u = 100\nground.field_max_u = 150\n", t, errors));
    CHECK(t.ground.field_max_u == 200);
    CHECK(errors.find("ground: adjusted") != std::string::npos);
}

TEST_CASE("An old tuning file's stand-in keys are reported, and the rest still loads") {
    Tuning t;
    std::string errors;
    CHECK_FALSE(from_tuning("stand_in.speed_u_s = 110\ncamera.lead_u = 33\n", t, errors));
    CHECK(errors.find("line 1: unknown key stand_in.speed_u_s") != std::string::npos);
    CHECK(t.camera.lead_u == doctest::Approx(33.0f));
    // The test builds' far merge (#408, decided 46), read as it stands: that line alone is let go.
    errors.clear();
    CHECK_FALSE(
        from_tuning("format = 62\nsound.gun_merge_u = 1500\nsound.other_guns = 0.5\n", t, errors));
    CHECK(errors == "line 2: unknown key sound.gun_merge_u\n");
    CHECK(t.sound.other_guns == doctest::Approx(0.5f));
}

TEST_CASE("The file says its format; files from before real planes are format 1") {
    const std::string text = to_tuning(Tuning{});
    CHECK(text.find("format = 73\n") != std::string::npos);
    CHECK(text.find("calibre.rifle.damage = 3.5\n") != std::string::npos); // (#429)
    CHECK(text.find("price.priced_rifle_damage = 1\n") != std::string::npos);
    // Format 59 (#419): how fast engines turn, for the tachometer and the engines' sound.
    CHECK(text.find("revs.idle_share = 0.16666667\n") != std::string::npos);
    CHECK(text.find("revs.settle_s = 1\n") != std::string::npos);
    // Where sounds are heard (#210).
    CHECK(text.find("sound.falloff_u = 400\n") != std::string::npos);
    CHECK(text.find("sound.range_u = 6000\n") != std::string::npos);
    CHECK(text.find("sound.height_factor = 20\n") != std::string::npos);
    CHECK(text.find("sound.doppler = 0.5\n") != std::string::npos);
    CHECK(text.find("sound.speed_u_s = 488\n") != std::string::npos);
    CHECK(text.find("sound.muffle_from = 0.3\n") != std::string::npos);
    CHECK(text.find("sound.muffle_depth = 5\n") != std::string::npos);
    CHECK(text.find("sound.pan_edge = 0.8\n") != std::string::npos);
    CHECK(text.find("sound.twin_detune = 0.004\n") != std::string::npos); // (#407)
    CHECK(text.find("sound.own_engine = 0.4\n") != std::string::npos);    // (#407, in flight)
    // Sound Mode's SIMULATION (#407, format 57): the canopy, an open cockpit, your engine.
    CHECK(text.find("sound.canopy_hz = 1200\n") != std::string::npos);
    CHECK(text.find("sound.canopy_gain = 0.5\n") != std::string::npos);
    CHECK(text.find("sound.open_cockpit_hz = 3000\n") != std::string::npos);
    CHECK(text.find("sound.open_cockpit_gain = 0.7\n") != std::string::npos);
    CHECK(text.find("sound.sim_own_engine = 1\n") != std::string::npos);
    // Format 58 (#407): your own engine through your cockpit, and the engines' high-cut.
    CHECK(text.find("sound.sim_own_canopy_hz = 2000\n") != std::string::npos);
    CHECK(text.find("sound.sim_own_open_cockpit_hz = 4500\n") != std::string::npos);
    CHECK(text.find("sound.engine_highcut = 1\n") != std::string::npos);
    CHECK(text.find("sound.engine_voices = 8\n") != std::string::npos);
    // Format 60 (#408): your own guns, the gun model's and voice's numbers, and 48 voices; 61:
    // your guns turned down against your engine.
    CHECK(text.find("sound.own_guns = 0.4\n") != std::string::npos);
    CHECK(text.find("sound.sim_own_guns = 0.63\n") != std::string::npos);
    CHECK(text.find("sound.own_gunner = 0.7\n") != std::string::npos);
    CHECK(text.find("sound.gun_level_spread = 0.5\n") != std::string::npos);
    CHECK(text.find("sound.gun_detune = 0.02\n") != std::string::npos);
    CHECK(text.find("sound.gun_start_ms = 25\n") != std::string::npos);
    CHECK(text.find("sound.gun_ceiling_db = -3\n") != std::string::npos);
    // Format 65 (#408): other planes' guns.
    CHECK(text.find("sound.other_guns = 1\n") != std::string::npos);
    CHECK(text.find("sound.gun_voices = 8\n") != std::string::npos);
    CHECK(text.find("sound.gun_merge_u") == std::string::npos); // gone (decided 46)
    CHECK(text.find("sound.gun_far_hz = 1500\n") != std::string::npos);
    // Format 66 (#408): hits; 73 (#463): those on other planes turned down.
    CHECK(text.find("sound.hits_on_you = 1.4\n") != std::string::npos);
    CHECK(text.find("sound.your_hits = 0.25\n") != std::string::npos);
    CHECK(text.find("sound.other_hits = 0.18\n") != std::string::npos);
    CHECK(text.find("sound.hit_voices = 6\n") != std::string::npos);
    // Format 67 (#409): bombs.
    CHECK(text.find("sound.blasts = 1\n") != std::string::npos);
    CHECK(text.find("sound.whistles = 1\n") != std::string::npos);
    CHECK(text.find("sound.blast_far_hz = 3500\n") != std::string::npos);
    // Format 68 (#409): crashes.
    CHECK(text.find("sound.crashes = 1\n") != std::string::npos);
    CHECK(text.find("sound.own_crash = 1.6\n") != std::string::npos);
    CHECK(text.find("sound.collisions = 1\n") != std::string::npos);
    CHECK(text.find("sound.own_collision = 1.5\n") != std::string::npos);
    CHECK(text.find("sound.slide_long_s = 2.5\n") != std::string::npos);
    CHECK(text.find("sound.slide_short_s = 1.5\n") != std::string::npos);
    CHECK(text.find("sound.death_fade_s = 1\n") != std::string::npos);
    // Format 71 (#410): your wounds.
    CHECK(text.find("sound.wound_hz = 500\n") != std::string::npos);
    CHECK(text.find("sound.wound_loss_db = 8\n") != std::string::npos);
    CHECK(text.find("sound.wound_first_s = 4\n") != std::string::npos);
    CHECK(text.find("sound.wound_second_s = 5\n") != std::string::npos);
    CHECK(text.find("sound.wound_dull_hz = 7000\n") != std::string::npos);
    CHECK(text.find("sound.wound_dull_2_hz = 2500\n") != std::string::npos);
    CHECK(text.find("sound.wound_cockpit = 0.5\n") != std::string::npos);
    CHECK(text.find("sound.wound_ringing = 1\n") != std::string::npos);
    // Format 70 (#410): hurt and dying engines, and gliding.
    CHECK(text.find("sound.engine_miss = 0.25\n") != std::string::npos);
    CHECK(text.find("sound.engine_knock = 1\n") != std::string::npos);
    CHECK(text.find("sound.shot_out_s = 1.2\n") != std::string::npos);
    CHECK(text.find("sound.burnt_out_s = 0.8\n") != std::string::npos);
    CHECK(text.find("sound.sputter_s = 3\n") != std::string::npos);
    CHECK(text.find("sound.backfire = 2\n") != std::string::npos);
    CHECK(text.find("sound.howl_over = 0.25\n") != std::string::npos);
    CHECK(text.find("sound.glide_prop = 1\n") != std::string::npos);
    CHECK(text.find("sound.glide_prop_rpm = 130\n") != std::string::npos);
    CHECK(text.find("sound.glide_wind = 1\n") != std::string::npos);
    // Format 69 (#409): flak.
    CHECK(text.find("sound.flak_bursts = 1\n") != std::string::npos);
    CHECK(text.find("sound.flak_fire = 0.5\n") != std::string::npos);
    CHECK(text.find("sound.flak_near_u = 900\n") != std::string::npos);
    CHECK(text.find("sound.flak_guns = 1\n") != std::string::npos);
    CHECK(text.find("sound.flak_voices = 4\n") != std::string::npos);
    CHECK(text.find("sound.blast_voices = 12\n") != std::string::npos);
    CHECK(text.find("sound.whistle_voices = 6\n") != std::string::npos);
    CHECK(text.find("sound.voice_cap = 48\n") != std::string::npos);
    CHECK(text.find("sound.music_voices = 8\n") != std::string::npos);
    CHECK(text.find("bots.sos_retry_s = 60\n") != std::string::npos);        // (#361 step 3B)
    CHECK(text.find("look.height_aid_full_u = 100\n") != std::string::npos); // (#394)
    // The skill ladder (#432), and the bots' levels and targets (#375).
    CHECK(text.find("skill.aim_deg_1 = 11\n") != std::string::npos);
    CHECK(text.find("skill.judge_10 = 1\n") != std::string::npos);
    CHECK(text.find("skill.maneuver_deg_1 = 60\n") != std::string::npos);
    CHECK(text.find("skill.speed_margin_4 = 1.2\n") != std::string::npos);
    CHECK(text.find("skill.regain_deg_7 = 4\n") != std::string::npos);
    CHECK(text.find("skill.notice_s_10 = 0.3\n") != std::string::npos);
    CHECK(text.find("skill.press_s_1 = 2\n") != std::string::npos);
    CHECK(text.find("skill.wave_step = 1.5\n") != std::string::npos);
    CHECK(text.find("bots.rookie_level = 1\n") != std::string::npos);
    CHECK(text.find("bots.ace_level = 10\n") != std::string::npos);
    CHECK(text.find("bots.rookie_wave") == std::string::npos); // gone
    CHECK(text.find("bots.attack_u = 300\n") != std::string::npos);
    CHECK(text.find("bots.drop_u = 2500\n") != std::string::npos);
    CHECK(text.find("bots.wing_drop_share = 1.5\n") != std::string::npos);
    CHECK(text.find("bots.pick_turn_u = 8\n") != std::string::npos);
    CHECK(text.find("bots.break_s = 1\n") != std::string::npos);
    CHECK(text.find("bots.avoid_share = 0.4\n") != std::string::npos);
    CHECK(text.find("bots.shot_deg = 30\n") != std::string::npos);
    CHECK(text.find("bots.tail_deg = 60\n") != std::string::npos);
    // The bots' skills and "low" (#361 step 3).
    CHECK(text.find("bots.seasoned_level = 4\n") != std::string::npos);
    CHECK(text.find("bots.low_fuel = 0.25\n") != std::string::npos);
    // Multiplayer (#338): its numbers. The game rules (#361) set the time at base, the respawn,
    // the SOS vote, the runway's cooldown and the chain's window: those keys are gone.
    CHECK(text.find("mp.wave_per_player = 0.5\n") != std::string::npos);
    for (const char* key : {"mp.base_s", "mp.respawn_s", "mp.sos_confirm_s", "base.closed_s",
                            "score.chain_window_s"}) {
        CAPTURE(key);
        CHECK(text.find(key) == std::string::npos);
    }
    CHECK(text.find("net.snapshot_hz = 30\n") != std::string::npos);
    CHECK(text.find("net.timeout_s = 20\n") != std::string::npos);
    // Armour by zone (#315): an armoured zone's share, the weight's costs, the zone's price.
    CHECK(text.find("upgrade.armour_share = 0.5\n") != std::string::npos);
    CHECK(text.find("upgrade.armour_pilot") == std::string::npos);
    CHECK(text.find("upgrade.weight_climb = 1\n") != std::string::npos);
    CHECK(text.find("upgrade.weight_speed = 0.3\n") != std::string::npos);
    CHECK(text.find("upgrade.weight_stall = 0.5\n") != std::string::npos);
    CHECK(text.find("price.armour_zone = 500\n") != std::string::npos);
    CHECK(text.find("price.sealed_tanks = 700\n") != std::string::npos);
    CHECK(text.find("price.armour =") == std::string::npos);
    // The mission intro (#233).
    CHECK(text.find("intro.delay_s = 1\n") != std::string::npos);
    CHECK(text.find("intro.slide_s = 1\n") != std::string::npos);
    CHECK(text.find("intro.swing_s = 2\n") != std::string::npos);
    CHECK(text.find("intro.dark_share = 0.5\n") != std::string::npos);
    // The co-op opening (#233): the formation's fly-in and the camera's glide.
    CHECK(text.find("intro.co_op_fly_in_s = 6\n") != std::string::npos);
    CHECK(text.find("intro.co_op_glide_s = 1\n") != std::string::npos);
    // Crash sites C (#239): the death screen's wait.
    CHECK(text.find("look.death_wait_s = 1.5\n") != std::string::npos);
    // Crash sites B (#238): the wreck's fire, charring and smoke.
    CHECK(text.find("look.wreck_fire_s = 120\n") != std::string::npos);
    CHECK(text.find("look.wreck_dying_s = 30\n") != std::string::npos);
    CHECK(text.find("look.wreck_smoke_s = 300\n") != std::string::npos);
    CHECK(text.find("look.wreck_smoke_late_share = 0.5\n") != std::string::npos);
    CHECK(text.find("look.wreck_smoke_lower_s = 10\n") != std::string::npos);
    // Crash sites (#237): wrecks stay, at most look.wreck_max; the scorch disc has gone.
    CHECK(text.find("look.wreck_max = 30\n") != std::string::npos);
    CHECK(text.find("look.wreck_steep_deg = 50\n") != std::string::npos);
    CHECK(text.find("look.wreck_shallow_deg = 20\n") != std::string::npos);
    CHECK(text.find("look.scorch_fade_s") == std::string::npos);
    // The fits' prices by their gain (#267).
    CHECK(text.find("price.gain_engine = 0.1\n") != std::string::npos);
    CHECK(text.find("price.gain_bombs_lb = 500\n") != std::string::npos);
    CHECK(text.find("price.fit_floor = 0.25\n") != std::string::npos);
    // The new calibres' keys read their own calibre (#265).
    CHECK(text.find("calibre.cannon30l.speed_u_s = 356\n") != std::string::npos);
    CHECK(text.find("calibre.cannon57.damage = 23\n") != std::string::npos);
    CHECK(text.find("calibre.cannon30.life_s = 1\n") != std::string::npos);
    CHECK(text.find("price.step_growth = 1.3\n") != std::string::npos);
    CHECK(text.find("look.bomb_px = 4.5\n") != std::string::npos);
    CHECK(text.find("look.bomb_min_px = 3\n") != std::string::npos);
    CHECK(text.find("look.crater_max = 60\n") != std::string::npos);
    CHECK(text.find("ai.avoid_s = 1.5\n") != std::string::npos);
    CHECK(text.find("ai.avoid_u = 60\n") != std::string::npos);
    CHECK(text.find("ai.avoid_first_frac = 0.5\n") != std::string::npos);
    CHECK(text.find("ai.avoid_best_frac = 1\n") != std::string::npos);
    CHECK(text.find("ai.avoid_step_frac = 0.1\n") != std::string::npos);
    CHECK(text.find("ai.escape_pitch_deg = 30\n") != std::string::npos);
    CHECK(text.find("look.fuel_blink_slow_hz = 1\n") != std::string::npos);
    CHECK(text.find("look.fuel_blink_fast_hz = 6\n") != std::string::npos);
    CHECK(text.find("look.wag_quiver_px = 1.5\n") != std::string::npos);
    CHECK(text.find("look.wag_quiver_hz = 1.4\n") != std::string::npos);
    CHECK(text.find("look.wag_overshoot = 0.25\n") != std::string::npos);
    CHECK(text.find("look.wag_settle_s = 0.5\n") != std::string::npos);
    CHECK(text.find("damage.fall_wing_turn_deg_s = 14\n") != std::string::npos);
    CHECK(text.find("damage.fall_wing_roll_deg_s = 120\n") != std::string::npos);
    CHECK(text.find("damage.fall_tail_yaw_deg_s = 60\n") != std::string::npos);
    CHECK(text.find("damage.fall_engine_pitch_deg") == std::string::npos);
    CHECK(text.find("upgrade.engine_speed") == std::string::npos); // the fits set it (#267)
    CHECK(text.find("upgrade.ammo_step = 0.5\n") != std::string::npos);
    CHECK(text.find("base.bomber_delay_s = 30\n") != std::string::npos);
    CHECK(text.find("score.tier_untouched = 0.5\n") != std::string::npos);
    CHECK(text.find("cockpit.mark_step = 0.08\n") != std::string::npos);
    CHECK(text.find("autotarget.slight_strength = 0.25\n") != std::string::npos);
    CHECK(tuning_format(text) == kTuningFormat);
    CHECK(tuning_format("# old\ncamera.lead_u = 40\nflight.ceiling_u = 240\n") == 1);
    CHECK(tuning_format("") == 1);
    // alpha.5's file (format 2) is older too, so it's set aside.
    CHECK(tuning_format("format = 2\nscale.tank_s_per_hour = 133.33\n") == 2);
    CHECK(2 < kTuningFormat);
    CHECK(3 < kTuningFormat);  // alpha.9's too
    CHECK(4 < kTuningFormat);  // v0.1.0-pre's too
    CHECK(5 < kTuningFormat);  // and pre.3's
    CHECK(6 < kTuningFormat);  // and pre.4's to pre.9's
    CHECK(7 < kTuningFormat);  // and pre.10's to pre.18's
    CHECK(8 < kTuningFormat);  // and pre.19's to pre.25's
    CHECK(10 < kTuningFormat); // and pre.28's to pre.33's (the smaller ammunition tiers)
    CHECK(11 < kTuningFormat); // and pre.34's on (the weaker engine upgrade)
    CHECK(12 < kTuningFormat); // and pre.42's (the old hit table)
    CHECK(13 < kTuningFormat); // and pre.43's (the surer fires)
    CHECK(14 < kTuningFormat); // and pre.46's (the weaker limp mode)
    CHECK(15 < kTuningFormat); // and pre.48's (the later gauge faults)
    CHECK(17 < kTuningFormat); // and pre.52's (the slower stall nose drop)
    CHECK(18 < kTuningFormat); // and pre.53's (the draggier planes)
    CHECK(19 < kTuningFormat); // and pre.55's (the old crash falls)
    CHECK(20 < kTuningFormat); // and pre.56's (the old stall rules)
    CHECK(21 < kTuningFormat); // and pre.57's (the tight wing spiral)
    CHECK(22 < kTuningFormat); // and pre.58's (no Maneuver roll)
    CHECK(26 < kTuningFormat); // and the 3 x 2 px bomb's (look.bomb_px)
    CHECK(27 < kTuningFormat); // and the scorch-disc bomb craters' (look.crater_max)
    CHECK(31 < kTuningFormat); // and format 31's (the shorter collision look-ahead)
    CHECK(33 < kTuningFormat); // and format 33's (the 30,000 ft ceiling)
    CHECK(35 < kTuningFormat); // and the calibres' (format 35, before the 65,000 ft ceiling)
    CHECK(36 < kTuningFormat); // and the 65,000 ft ceiling's (format 36, with the flat engine step)
    CHECK(38 < kTuningFormat); // and the scorch-disc crashes' (look.scorch_fade_s, until format 39)
    CHECK(39 < kTuningFormat); // and crash sites A's, before the wrecks burned (look.wreck_fire_s)
    CHECK(42 < kTuningFormat); // and the one-step armour's (upgrade.armour_pilot, price.armour)
    CHECK(62 < kTuningFormat); // and the far merge's (sound.gun_merge_u, until format 65)
    CHECK(65 < kTuningFormat); // and the guns before the hits (#408)
    CHECK(text.find("flight.level_power = ") != std::string::npos);
    CHECK(text.find("damage.enemy_engine_share = 0.625\n") != std::string::npos);
    CHECK(text.find("hit.behind.tail = 25\n") != std::string::npos);
    CHECK(text.find("flight.height_share = ") != std::string::npos);
    Tuning t;
    std::string errors;
    CHECK(from_tuning(text, t, errors)); // the format line itself is no error
    CHECK(errors.empty());
}

TEST_CASE("Each plane's own flight numbers aren't in the file: they come from its real stats") {
    const std::string text = to_tuning(Tuning{});
    for (const char* gone :
         {"flight.max_level_u_s", "flight.turn_rate_deg_s", "flight.stall_u_s", "flight.tank_s",
          "flight.best_glide_u_s", "flight.glide_ratio", "flight.glide_drag", "weapon.rounds"}) {
        CAPTURE(gone);
        CHECK(text.find(gone) == std::string::npos);
    }
    CHECK(text.find("flight.ceiling_u = 1300\n") != std::string::npos);
    CHECK(text.find("flight.climb_fade_from = 0.8\n") != std::string::npos);
    CHECK(text.find("look.zoom_height_u = 600\n") != std::string::npos);
}

TEST_CASE("A bomb's drawn size is tuned in look.bomb_px (2 to 24 pixels), its floor in "
          "look.bomb_min_px (1 to 12)") {
    Tuning t;
    CHECK(t.look.bomb_px == doctest::Approx(4.5f)); // a little over its real 3.5 (#305)
    CHECK(t.look.bomb_min_px == doctest::Approx(3.0f));
    // The same numbers --bomb-sheet draws with, so the sheet never drifts from the game.
    CHECK(t.look.bomb_px == kBombLookPx);
    CHECK(t.look.bomb_min_px == kBombMinPx);
    std::string errors;
    CHECK(from_tuning("look.bomb_px = 12\n", t, errors));
    CHECK(t.look.bomb_px == doctest::Approx(12.0f));
    CHECK(from_tuning("look.bomb_px = 2\nlook.bomb_min_px = 5\n", t, errors));
    CHECK(t.look.bomb_px == doctest::Approx(2.0f));
    CHECK(t.look.bomb_min_px == doctest::Approx(5.0f));
    errors.clear();
    CHECK_FALSE(from_tuning("look.bomb_px = 100\n", t, errors));
    CHECK(t.look.bomb_px <= 24.0f);
    CHECK_FALSE(errors.empty());
    errors.clear();
    CHECK_FALSE(from_tuning("look.bomb_min_px = 0.5\n", t, errors));
    CHECK(t.look.bomb_min_px >= 1.0f);
    CHECK_FALSE(errors.empty());
}

TEST_CASE("Crash sites: look.wreck_max and the looks' split, the shallow kept below the steep") {
    Tuning t;
    // The defaults are the wrecks' own (core/wreck.hpp, core/wreck_site.hpp).
    CHECK(t.look.wreck_max == doctest::Approx(static_cast<float>(kWreckMax)));
    CHECK(t.look.wreck_max == doctest::Approx(30.0f));
    CHECK(t.look.wreck_steep_deg == doctest::Approx(kWreckSteepDeg));
    CHECK(t.look.wreck_shallow_deg == doctest::Approx(kWreckShallowDeg));
    std::string errors;
    CHECK(
        from_tuning("look.wreck_max = 50\nlook.wreck_steep_deg = 60\nlook.wreck_shallow_deg = 30\n",
                    t, errors));
    CHECK(t.look.wreck_max == doctest::Approx(50.0f));
    CHECK(t.look.wreck_steep_deg == doctest::Approx(60.0f));
    CHECK(t.look.wreck_shallow_deg == doctest::Approx(30.0f));
    // Out of range: clamped.
    errors.clear();
    CHECK_FALSE(from_tuning("look.wreck_max = 0\nlook.wreck_steep_deg = 95\n", t, errors));
    CHECK(t.look.wreck_max >= 1.0f);
    CHECK(t.look.wreck_steep_deg <= 89.0f);
    // A shallow split at or past the steep one leaves no torn-up wrecks: it's put just below.
    errors.clear();
    CHECK_FALSE(from_tuning("look.wreck_steep_deg = 30\nlook.wreck_shallow_deg = 40\n", t, errors));
    CHECK(t.look.wreck_shallow_deg < t.look.wreck_steep_deg);
    CHECK(t.look.wreck_shallow_deg == doctest::Approx(29.0f));
    CHECK(errors.find("look: adjusted wreck_shallow_deg") != std::string::npos);
}

TEST_CASE("Crash sites: the fire's and smoke's timings, the dying down kept within the burn") {
    Tuning t;
    // The defaults are core/wreck_fx.hpp's start values.
    CHECK(t.look.wreck_fx == WreckFxParams{});
    CHECK(t.look.wreck_fx.fire_s == doctest::Approx(120.0f));
    CHECK(t.look.wreck_fx.dying_s == doctest::Approx(30.0f));
    CHECK(t.look.wreck_fx.smoke_s == doctest::Approx(300.0f));
    CHECK(t.look.wreck_fx.smoke_late_share == doctest::Approx(0.5f));
    CHECK(t.look.wreck_fx.smoke_lower_s == doctest::Approx(10.0f));
    std::string errors;
    CHECK(from_tuning("look.wreck_fire_s = 90\nlook.wreck_dying_s = 20\nlook.wreck_smoke_s = 240\n"
                      "look.wreck_smoke_late_share = 0.4\nlook.wreck_smoke_lower_s = 15\n",
                      t, errors));
    CHECK(t.look.wreck_fx.fire_s == doctest::Approx(90.0f));
    CHECK(t.look.wreck_fx.dying_s == doctest::Approx(20.0f));
    CHECK(t.look.wreck_fx.smoke_s == doctest::Approx(240.0f));
    CHECK(t.look.wreck_fx.smoke_late_share == doctest::Approx(0.4f));
    CHECK(t.look.wreck_fx.smoke_lower_s == doctest::Approx(15.0f));
    // And they round-trip through the file.
    Tuning back;
    errors.clear();
    CHECK(from_tuning(to_tuning(t), back, errors));
    CHECK(back.look.wreck_fx == t.look.wreck_fx);
    // Out of range: clamped.
    errors.clear();
    CHECK_FALSE(from_tuning("look.wreck_fire_s = 1\nlook.wreck_smoke_s = 99999\n"
                            "look.wreck_smoke_late_share = 0\nlook.wreck_smoke_lower_s = 0\n",
                            t, errors));
    CHECK(t.look.wreck_fx.fire_s >= 10.0f);
    CHECK(t.look.wreck_fx.smoke_s <= 1800.0f);
    CHECK(t.look.wreck_fx.smoke_late_share >= 0.1f);
    CHECK(t.look.wreck_fx.smoke_lower_s >= 0.5f);
    // Dying down for longer than it burns: kept to the burn.
    errors.clear();
    CHECK_FALSE(from_tuning("look.wreck_fire_s = 60\nlook.wreck_dying_s = 80\n", t, errors));
    CHECK(t.look.wreck_fx.dying_s == doctest::Approx(60.0f));
    CHECK(errors.find("look: adjusted wreck_dying_s") != std::string::npos);
}

TEST_CASE("How many craters a sortie keeps is look.crater_max, from 1 to 500") {
    Tuning t;
    CHECK(t.look.crater_max == doctest::Approx(60.0f));
    std::string errors;
    CHECK(from_tuning("look.crater_max = 100\n", t, errors));
    CHECK(t.look.crater_max == doctest::Approx(100.0f));
    errors.clear();
    CHECK_FALSE(from_tuning("look.crater_max = 0\n", t, errors));
    CHECK(t.look.crater_max >= 1.0f);
    CHECK_FALSE(errors.empty());
}
