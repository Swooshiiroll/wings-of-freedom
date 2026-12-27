#include "core/rules_page.hpp"

#include <set>
#include <string>
#include <vector>

#include "core/planes.hpp"
#include "core/slots.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The GAME RULES page's keys and mouse, and the rules saved (#361, step 2B).

namespace {

RulesContext slot_ctx(bool allied = false) {
    RulesContext c;
    c.multiplayer = false;
    c.allied_pilot = allied;
    return c;
}

const RuleLine& lit_line(const RulesPage& p, const RulesContext& ctx, const GameRules& r) {
    static std::vector<RuleLine> lines;
    lines = rules_lines(ctx, r);
    return lines[static_cast<std::size_t>(p.lit)];
}

// Lights rule `id` with Down presses from the top (it must be one that can be lit).
RulesPage lit_on(const RulesContext& ctx, GameRules& r, RuleId id) {
    RulesPage p = rules_open(ctx, r);
    for (int i = 0; i < 60 && lit_line(p, ctx, r).id != id; ++i) {
        (void)rules_input(p, ctx, r, MenuInput::Down, kRulesArea);
    }
    REQUIRE(lit_line(p, ctx, r).id == id);
    return p;
}

} // namespace

TEST_CASE("The page opens on its first rule, and Up and Down skip what can't be lit") {
    const RulesContext ctx = slot_ctx();
    GameRules r = default_rules(ctx);
    RulesPage p = rules_open(ctx, r);
    CHECK(lit_line(p, ctx, r).id == RuleId::EnemyUS); // a German pilot's first tick
    std::set<RuleId> seen;
    for (int i = 0; i < 40; ++i) {
        const RuleLine& l = lit_line(p, ctx, r);
        CHECK(line_choosable(l)); // never a heading, a blank line or a greyed row
        seen.insert(l.id);
        (void)rules_input(p, ctx, r, MenuInput::Down, kRulesArea);
    }
    CHECK(seen.count(RuleId::Back) == 1);
    CHECK(seen.count(RuleId::Cooldown) == 1); // under Cooldown it applies
    CHECK(seen.count(RuleId::MultTimer) == 1);
    // Round the ends: Up from the first is BACK.
    p = rules_open(ctx, r);
    (void)rules_input(p, ctx, r, MenuInput::Up, kRulesArea);
    CHECK(lit_line(p, ctx, r).id == RuleId::Back);
    // The lit line stays shown.
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    CHECK(p.lit >= p.top);
    CHECK(p.lit < p.top + rules_shown(lines, p.top, kRulesArea));
}

TEST_CASE("Left and Right step a rule round its choices; a slot's SOS has no Once per Player") {
    const RulesContext ctx = slot_ctx();
    GameRules r = default_rules(ctx);
    RulesPage p = lit_on(ctx, r, RuleId::Waves);
    CHECK(rules_input(p, ctx, r, MenuInput::Right, kRulesArea) == RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Double);
    CHECK(rules_input(p, ctx, r, MenuInput::Right, kRulesArea) == RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Quarter); // round
    CHECK(rules_input(p, ctx, r, MenuInput::Left, kRulesArea) == RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Double);

    p = lit_on(ctx, r, RuleId::Sos);
    std::set<SosRule> sos;
    for (int i = 0; i < 8; ++i) {
        (void)rules_input(p, ctx, r, MenuInput::Right, kRulesArea);
        sos.insert(r.sos);
    }
    CHECK(sos.size() == 4);
    CHECK(sos.count(SosRule::OncePerPlayer) == 0);

    // A timed row goes through its choices.
    p = lit_on(ctx, r, RuleId::Cooldown);
    (void)rules_input(p, ctx, r, MenuInput::Right, kRulesArea);
    CHECK(r.cooldown_s == 150);
    (void)rules_input(p, ctx, r, MenuInput::Right, kRulesArea);
    (void)rules_input(p, ctx, r, MenuInput::Right, kRulesArea);
    CHECK(r.cooldown_s == 30); // past 3 min, round to 30 s
    CHECK(rules_input(p, ctx, r, MenuInput::Select, kRulesArea) == RulesDo::Changed); // Enter: on
    CHECK(r.cooldown_s == 45);
}

TEST_CASE("Ticks: Enter or Left/Right tick a nation, the last on the page stays ticked") {
    const RulesContext german = slot_ctx();
    GameRules r = default_rules(german);
    r.enemy_nations = kEnemyUS | kEnemyUK; // a slot from before Japan
    RulesPage p = lit_on(german, r, RuleId::EnemyUS);
    CHECK(rules_input(p, german, r, MenuInput::Right, kRulesArea) == RulesDo::Changed);
    CHECK(r.enemy_nations == kEnemyUK);
    CHECK(rules_input(p, german, r, MenuInput::Left, kRulesArea) == RulesDo::Changed);
    CHECK(r.enemy_nations == (kEnemyUS | kEnemyUK)); // ticked again
    CHECK(rules_input(p, german, r, MenuInput::Select, kRulesArea) == RulesDo::Changed);
    CHECK(r.enemy_nations == kEnemyUK);
    p = lit_on(german, r, RuleId::Back);
    CHECK(rules_input(p, german, r, MenuInput::Right, kRulesArea) == RulesDo::None); // Enter only
    p = lit_on(german, r, RuleId::EnemyUK);
    CHECK(rules_input(p, german, r, MenuInput::Select, kRulesArea) == RulesDo::None);
    CHECK(r.enemy_nations == kEnemyUK); // the last one stays

    const RulesContext allied = slot_ctx(true);
    GameRules a = default_rules(allied);
    RulesPage q = rules_open(allied, a);
    CHECK(lit_line(q, allied, a).id == RuleId::EnemyGermany);
    CHECK(rules_input(q, allied, a, MenuInput::Select, kRulesArea) == RulesDo::Changed);
    CHECK(a.enemy_nations == (kEnemyUS | kEnemyUK | kEnemyJapan)); // the Axis pilot's ticks kept
    CHECK_FALSE(rules_step(allied, a, RuleId::EnemyJapan, 1));     // the last of the Axis stays
    CHECK_FALSE(rules_step(allied, a, RuleId::EnemyUS, 1));        // not on this page
    // A slot from before Japan shows both ticked: unticking Germany leaves Japan.
    a.enemy_nations = kEnemyUS | kEnemyUK;
    CHECK(rules_step(allied, a, RuleId::EnemyGermany, 1));
    CHECK(a.enemy_nations == (kEnemyUS | kEnemyUK | kEnemyJapan));
}

TEST_CASE("RESET TO DEFAULTS, BACK and Esc; a read-only page only moves and goes back") {
    const RulesContext ctx = slot_ctx();
    GameRules r = default_rules(ctx);
    r.waves = WaveScaling::Half;
    r.multiplier = MultiplierRule::Persistent;
    RulesPage p = lit_on(ctx, r, RuleId::Reset);
    CHECK(rules_input(p, ctx, r, MenuInput::Select, kRulesArea) == RulesDo::Changed);
    CHECK(r == default_rules(ctx));
    CHECK(lit_line(p, ctx, r).id == RuleId::Reset);
    CHECK(rules_input(p, ctx, r, MenuInput::Select, kRulesArea) == RulesDo::None); // nothing left
    p = lit_on(ctx, r, RuleId::Back);
    CHECK(rules_input(p, ctx, r, MenuInput::Select, kRulesArea) == RulesDo::Back);
    CHECK(rules_input(p, ctx, r, MenuInput::Back, kRulesArea) == RulesDo::Back);

    RulesContext guest;
    guest.read_only = true;
    GameRules host = default_rules(guest);
    const GameRules kept = host;
    RulesPage g = lit_on(guest, host, RuleId::Waves);
    CHECK(rules_input(g, guest, host, MenuInput::Right, kRulesArea) == RulesDo::None);
    CHECK(rules_input(g, guest, host, MenuInput::Select, kRulesArea) == RulesDo::None);
    CHECK(host == kept);
}

TEST_CASE("When the rows change round it, the lit line stays on its rule") {
    const RulesContext mp; // the lobby's: Delay shows only under Time Delay
    GameRules r = default_rules(mp);
    RulesPage p = lit_on(mp, r, RuleId::Life);
    (void)rules_input(p, mp, r, MenuInput::Right, kRulesArea); // Instant: Delay goes
    CHECK(r.life == LifeRule::Instant);
    CHECK(lit_line(p, mp, r).id == RuleId::Life);
    (void)rules_input(p, mp, r, MenuInput::Down, kRulesArea);
    CHECK(lit_line(p, mp, r).id == RuleId::RunwayTime); // no Delay between
}

TEST_CASE("The mouse: pointing lights a rule, a click steps it, back on its <") {
    const RulesContext ctx = slot_ctx();
    GameRules r = default_rules(ctx);
    RulesPage p = rules_open(ctx, r);
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    const int view_w = 640;
    const float x = rules_list_x(view_w);
    // The y of a line's text: down the lines from the top.
    const auto text_y = [&](int at) {
        float y = kRulesListY;
        for (int i = 0; i < at; ++i) {
            y += static_cast<float>(line_height(lines[static_cast<std::size_t>(i)]));
        }
        return y + static_cast<float>(line_text_y(lines[static_cast<std::size_t>(at)])) + 2.0f;
    };
    const int waves = line_of(lines, RuleId::Waves);
    CHECK(rules_hit(p, lines, view_w, kRulesArea, x + 20.0f, text_y(waves)) == waves);
    CHECK(rules_hit(p, lines, view_w, kRulesArea, x - 5.0f, text_y(waves)) == -1); // off the list
    CHECK(rules_hit(p, lines, view_w, kRulesArea, x + 20.0f, text_y(0)) == -1);    // a heading
    // The lit bar's foot (its text's foot plus 2 px) is still its line.
    CHECK(rules_hit(p, lines, view_w, kRulesArea, x + 20.0f, text_y(waves) + 7.5f) == waves);
    rules_hover(p, lines, waves);
    CHECK(p.lit == waves);
    // "< 1:1 >" ends 6 px in from the list's right: its "<" is 7 characters from there.
    const float right = x + kRulesListW - 6.0f;
    CHECK(rules_click(p, ctx, r, waves, right - 7.0f * 8.0f + 2.0f, view_w, kRulesArea) ==
          RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Half); // back
    CHECK(rules_click(p, ctx, r, waves, right - 2.0f, view_w, kRulesArea) == RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Standard); // on
    // A click on the label steps it on, never back (a stray click mustn't go easier).
    CHECK(rules_click(p, ctx, r, waves, x + 20.0f, view_w, kRulesArea) == RulesDo::Changed);
    CHECK(r.waves == WaveScaling::Double);
    // The wheel scrolls the list, never past its ends; the lit line stays (owner).
    RulesPage w = rules_open(ctx, r);
    const int lit = w.lit;
    rules_wheel(w, ctx, r, -3, kRulesArea);
    CHECK(w.top == 0);
    rules_wheel(w, ctx, r, 2, kRulesArea);
    CHECK(w.top == 2);
    CHECK(w.lit == lit);
    rules_wheel(w, ctx, r, 100, kRulesArea);
    CHECK(w.top + rules_shown(lines, w.top, kRulesArea) == static_cast<int>(lines.size()));
    CHECK(w.lit == lit);
}

TEST_CASE("The rules saved as text read back the same, and nothing wrong reads") {
    GameRules r;
    r.enemy_nations = kEnemyUS | kEnemyUK;
    r.style = FightStyle::HitRun;
    r.waves = WaveScaling::Double;
    r.friendly_fire = FriendlyFire::CollisionsOnly;
    r.penalty = Penalty::PlusMinus;
    r.enemy_aim = EnemyAim::Tight;
    r.player_aim = PlayerAim::None;
    r.collisions = Collisions::EnemiesOnly;
    r.life = LifeRule::WaveClear;
    r.delay_s = 25;
    r.runway_time_s = 60;
    r.runway = RunwayUsage::Once;
    r.return_window_s = 90;
    r.cooldown_s = 150;
    r.sos = SosRule::OncePerPlayer;
    r.voting = SosVoting::Open;
    r.vote_s = 30;
    r.sos_window_s = 60;
    r.points = PointsRule::Split;
    r.banks = BanksRule::Shared;
    r.multiplier = MultiplierRule::PerWave;
    r.mult_timer_s = 45;
    const std::string text = rules_to_text(r, "rules.");
    CHECK(text.find("rules.enemy_nations = us uk\n") != std::string::npos);
    CHECK(text.find("rules.style = hit-run\n") != std::string::npos);
    GameRules back;
    std::size_t at = 0;
    while (at < text.size()) {
        const std::size_t nl = text.find('\n', at);
        const std::string line = text.substr(at, nl - at);
        at = nl + 1;
        const std::size_t eq = line.find(" = ");
        REQUIRE(eq != std::string::npos);
        CHECK(rule_from_text(line.substr(6, eq - 6), line.substr(eq + 3), back));
    }
    CHECK(back == r);

    // Japan's tick is written and read back too.
    GameRules japan;
    japan.enemy_nations = kEnemyGermany | kEnemyJapan;
    CHECK(rules_to_text(japan, "rules.").find("rules.enemy_nations = de jp\n") !=
          std::string::npos);
    GameRules read;
    CHECK(rule_from_text("enemy_nations", "de jp", read));
    CHECK(read == japan);

    GameRules kept;
    CHECK_FALSE(rule_from_text("style", "sideways", kept));
    CHECK_FALSE(rule_from_text("cooldown_s", "100", kept)); // not one of its choices
    CHECK_FALSE(rule_from_text("cooldown_s", "12x", kept));
    CHECK_FALSE(rule_from_text("enemy_nations", "", kept)); // one always ticked
    CHECK_FALSE(rule_from_text("enemy_nations", "us fr", kept));
    CHECK_FALSE(rule_from_text("speed", "fast", kept));
    CHECK(kept == GameRules{});
}

TEST_CASE("A slot keeps its rules; one from before them has none, read as the defaults") {
    Progress g;
    g.nations[0].points = 300;
    SlotStamp stamp;
    stamp.version = "0.1.1";
    stamp.saved = "2026-12-15 10:00";
    stamp.rules.waves = WaveScaling::Half;
    stamp.rules.enemy_nations = kEnemyUK;
    stamp.has_rules = true;
    const std::string text = to_slot(g, stamp);
    CHECK(text.find("rules.waves = 1:2\n") != std::string::npos);
    Progress back;
    SlotStamp read;
    std::string errors;
    CHECK(from_slot(text, back, read, errors));
    CHECK(errors.empty());
    CHECK(read.has_rules);
    CHECK(read.rules == stamp.rules);
    CHECK(back.nations[0].points == 300);

    // From before #361: no rules lines.
    SlotStamp old;
    CHECK(from_slot("version = 0.1.0\nsaved = x\nus.points = 5\n", back, old, errors));
    CHECK_FALSE(old.has_rules);
    CHECK(old.rules == default_rules(slot_ctx()));
    // Without has_rules (a multiplayer save's stamp) nothing is written.
    SlotStamp none;
    CHECK(to_slot(g, none).find("rules.") == std::string::npos);
    // A rule not understood: reported, the rest read.
    SlotStamp bad;
    std::string said;
    CHECK_FALSE(from_slot("rules.waves = lots\nus.points = 7\n", back, bad, said));
    CHECK(said.find("line 1") != std::string::npos);
    CHECK(back.nations[0].points == 7);
}

TEST_CASE("A run's enemy is one of the slot's ticks; both ticked is today's draw") {
    for (int seed = 1; seed < 40; ++seed) {
        GameRules both;
        both.enemy_nations = kEnemyUS | kEnemyUK;
        Rng a{static_cast<std::uint64_t>(seed)};
        Rng b{static_cast<std::uint64_t>(seed)};
        CHECK(pick_run_enemy(Nation::Germany, both, a) == pick_enemy(Nation::Germany, b));
        CHECK(a.next_below(1000) == b.next_below(1000)); // the same draws taken
        GameRules uk;
        uk.enemy_nations = kEnemyUK;
        Rng c{static_cast<std::uint64_t>(seed)};
        Rng d{static_cast<std::uint64_t>(seed)};
        CHECK(pick_run_enemy(Nation::Germany, uk, c) == Nation::UK);
        CHECK(c.next_below(1000) == d.next_below(1000)); // no draw
    }
    // An Allied pilot fights the one ticked of Germany and Japan; with neither ticked, as in a slot
    // from before Japan, one of the two at random.
    bool met_germany = false;
    bool met_japan = false;
    for (std::uint64_t seed = 1; seed < 40; ++seed) {
        GameRules one;
        one.enemy_nations = kEnemyUS | kEnemyJapan;
        Rng e{seed};
        CHECK(pick_run_enemy(Nation::US, one, e) == Nation::Japan);
        one.enemy_nations = kEnemyUS | kEnemyUK;
        const Nation met = pick_run_enemy(Nation::UK, one, e);
        met_germany = met_germany || met == Nation::Germany;
        met_japan = met_japan || met == Nation::Japan;
        CHECK(alliance_of(met) == Alliance::Axis);
    }
    CHECK(met_germany);
    CHECK(met_japan);
}

TEST_CASE(
    "An older slot takes Options' old Enemy Aim and Collisions once; one with rules keeps its") {
    SlotStamp old; // no rules lines
    const GameRules taken = slot_rules_from(old, HeightRule::Strict, false);
    CHECK(taken.enemy_aim == EnemyAim::Tight);
    CHECK(taken.collisions == Collisions::EnemiesOnly);
    CHECK(taken.waves == WaveScaling::Standard); // the rest the defaults
    SlotStamp saved;
    saved.has_rules = true;
    saved.rules.enemy_aim = EnemyAim::Loose;
    saved.rules.collisions = Collisions::On;
    saved.rules.sos = SosRule::Disabled;
    CHECK(slot_rules_from(saved, HeightRule::Strict, false) == saved.rules); // settings.txt unread
}

TEST_CASE("A run flies the slot's rules; outside a save the defaults; Training only two of them") {
    GameRules slot = default_rules(slot_ctx());
    slot.waves = WaveScaling::Half;
    slot.runway = RunwayUsage::Open;
    slot.enemy_aim = EnemyAim::Tight;
    slot.collisions = Collisions::Off;
    CHECK(run_rules(slot, true, false) == slot);
    CHECK(run_rules(slot, false, false) == default_rules(slot_ctx()));
    const GameRules training = run_rules(slot, true, true);
    CHECK(training.enemy_aim == EnemyAim::Tight);
    CHECK(training.collisions == Collisions::Off);
    CHECK(training.waves == WaveScaling::Standard); // not the slot's
    CHECK(training.runway == RunwayUsage::Cooldown);
    CHECK(run_rules(slot, false, true) == default_rules(slot_ctx()));
}

TEST_CASE("A slot's rules are fixed after its first campaign run; an older slot's at once") {
    Progress g;
    SlotStamp stamp;
    stamp.version = "0.1.1";
    stamp.saved = "2026-12-15 10:00";
    stamp.has_rules = true;
    // Not flown yet: changeable.
    Progress back;
    SlotStamp read;
    std::string errors;
    CHECK(from_slot(to_slot(g, stamp), back, read, errors));
    CHECK_FALSE(read.rules_locked);
    CHECK_FALSE(slot_rules_locked(read));
    // Flown: fixed, and kept so.
    stamp.rules_locked = true;
    const std::string text = to_slot(g, stamp);
    CHECK(text.find("rules.locked = yes\n") != std::string::npos);
    SlotStamp again;
    CHECK(from_slot(text, back, again, errors));
    CHECK(slot_rules_locked(again));
    // From before the rules: fixed at once (owner).
    SlotStamp old;
    CHECK(from_slot("version = 0.1.0\nus.points = 5\n", back, old, errors));
    CHECK(slot_rules_locked(old));
    // Rules written before the lock (v0.1.1-pre.18 or pre.19, no lock line): fixed (owner).
    SlotStamp early;
    CHECK(from_slot("rules.waves = 1:1\nus.points = 5\n", back, early, errors));
    CHECK(slot_rules_locked(early));
    // A bad lock line is reported, and fails closed: fixed.
    SlotStamp bad;
    std::string said;
    CHECK_FALSE(from_slot("rules.locked = maybe\n", back, bad, said));
    CHECK(said.find("line 1") != std::string::npos);
    CHECK(slot_rules_locked(bad));
}

TEST_CASE("A flown save's page changes only the runway's rules (#481)") {
    RulesContext slot = slot_ctx(); // a slot after its first campaign run
    slot.read_only = true;
    RulesContext host; // the host's co-op save after its first battle
    host.read_only = true;
    host.host_locked = true;
    const std::set<RuleId> runway{RuleId::Runway, RuleId::ReturnWindow, RuleId::Cooldown};
    for (const RulesContext& ctx : {slot, host}) {
        CAPTURE(ctx.multiplayer);
        GameRules r = default_rules(ctx);
        r.banks = BanksRule::Shared;
        RulesPage p = rules_open(ctx, r);
        CHECK(lit_line(p, ctx, r).id == RuleId::Runway); // the first it can change, and shown
        CHECK(p.lit >= p.top);
        CHECK(line_of(rules_lines(ctx, r), RuleId::Cooldown) < // with the ones under it
              p.top + rules_shown(rules_lines(ctx, r), p.top, kRulesArea));
        // Every line in turn, by key and by click: nothing but the runway's moves.
        std::set<RuleId> moved;
        const std::vector<RuleLine> lines = rules_lines(ctx, r);
        for (int at = 0; at < static_cast<int>(lines.size()); ++at) {
            const RuleLine& l = lines[static_cast<std::size_t>(at)];
            if (!line_choosable(l) || l.id == RuleId::Back) {
                continue;
            }
            CAPTURE(l.label);
            for (const MenuInput in : {MenuInput::Left, MenuInput::Right, MenuInput::Select}) {
                GameRules now = r;
                RulesPage q{at, 0};
                const RulesDo did = rules_input(q, ctx, now, in, kRulesArea);
                CHECK((did == RulesDo::Changed) == (runway.count(l.id) == 1));
                CHECK(with_runway(r, now) == now); // and only its own three
                if (did == RulesDo::Changed) {
                    moved.insert(l.id);
                }
            }
            GameRules now = r;
            RulesPage q{at, 0};
            CHECK((rules_click(q, ctx, now, at, rules_list_x(640) + 10.0f, 640, kRulesArea) ==
                   RulesDo::Changed) == (runway.count(l.id) == 1));
        }
        CHECK(moved.count(RuleId::Runway) == 1);
        CHECK(moved.count(RuleId::Cooldown) == 1);
        CHECK(moved.count(RuleId::ReturnWindow) == (ctx.multiplayer ? 1u : 0u)); // one pilot: none
        CHECK_FALSE(rule_changeable(ctx, RuleId::Banks));
        CHECK_FALSE(rule_changeable(ctx, RuleId::Points));
        CHECK(line_of(lines, RuleId::Reset) < 0); // it would reset the rest too
    }
    RulesContext guest; // a player reads the host's, flown or not
    guest.read_only = true;
    CHECK_FALSE(rule_changeable(guest, RuleId::Runway));
    CHECK(rule_changeable(RulesContext{}, RuleId::Banks)); // not flown yet: every rule
}

TEST_CASE("with_runway takes the runway's three rules, and nothing else") {
    const GameRules kept;
    GameRules page;
    page.enemy_nations = kEnemyJapan;
    page.waves = WaveScaling::Double;
    page.life = LifeRule::Permadeath;
    page.runway_time_s = 60;
    page.sos = SosRule::Unlimited;
    page.points = PointsRule::Split;
    page.banks = BanksRule::Shared;
    page.multiplier = MultiplierRule::Persistent;
    CHECK(with_runway(kept, page) == kept);
    page.runway = RunwayUsage::Once;
    page.return_window_s = 90;
    page.cooldown_s = 45;
    GameRules want = kept;
    want.runway = RunwayUsage::Once;
    want.return_window_s = 90;
    want.cooldown_s = 45;
    CHECK(with_runway(kept, page) == want);
}

TEST_CASE("A flown slot keeps its lock and its new runway rules when saved") {
    SlotStamp stamp;
    stamp.has_rules = true;
    stamp.rules_locked = true;
    stamp.rules = default_rules(slot_ctx());
    stamp.rules.runway = RunwayUsage::Cooldown;
    stamp.rules.cooldown_s = 30;
    Progress back;
    SlotStamp read;
    std::string errors;
    CHECK(from_slot(to_slot(Progress{}, stamp), back, read, errors));
    CHECK(slot_rules_locked(read));
    CHECK(read.rules == stamp.rules);
}

TEST_CASE("A fixed slot's page is read-only and goes back to the plane screen") {
    RulesContext fixed = slot_ctx();
    fixed.read_only = true;
    GameRules r = default_rules(fixed);
    const GameRules kept = r;
    RulesPage p = lit_on(fixed, r, RuleId::Waves);
    CHECK(rules_input(p, fixed, r, MenuInput::Right, kRulesArea) == RulesDo::None);
    CHECK(r == kept);
    CHECK(rule_hint(fixed, RuleId::Back, r) == "Back to the plane screen.");
    RulesContext guest; // the lobby's, as before
    guest.read_only = true;
    CHECK(rule_hint(guest, RuleId::Back, r) == "The host sets the rules. Back to the lobby.");
    RulesContext host = guest; // the host's own co-op save, once its first battle has flown
    host.host_locked = true;
    CHECK(rule_hint(host, RuleId::Back, r) ==
          "Rules are locked, except Runway Usage. Back to the lobby.");
    CHECK(rule_hint(RulesContext{}, RuleId::Back, r) == "Back to the lobby.");
    const std::vector<RuleLine> lines = rules_lines(fixed, r);
    CHECK(line_of(lines, RuleId::Reset) < 0); // no RESET TO DEFAULTS
}
