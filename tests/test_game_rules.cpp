#include "core/game_rules.hpp"

#include <algorithm>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "core/base.hpp"
#include "core/bots.hpp"
#include "core/mp_screens.hpp"
#include "core/score.hpp"
#include "core/seats.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The game rules page and the bots' data (design/bots_and_rules.md; #361, step 1's mock-ups).

namespace {

const RuleLine* find(const std::vector<RuleLine>& lines, RuleId id) {
    const int at = line_of(lines, id);
    return at < 0 ? nullptr : &lines[static_cast<std::size_t>(at)];
}

RulesContext single(bool allied = false) {
    RulesContext ctx;
    ctx.multiplayer = false;
    ctx.allied_pilot = allied;
    return ctx;
}

bool red(const RulesContext& ctx, const GameRules& r, RuleId id) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    const RuleLine* l = find(lines, id);
    REQUIRE(l != nullptr);
    return l->red;
}

bool greyed(const RulesContext& ctx, const GameRules& r, RuleId id) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    const RuleLine* l = find(lines, id);
    REQUIRE(l != nullptr);
    return l->greyed;
}

} // namespace

TEST_CASE("The rules' defaults are today's game, and nothing on them is red") {
    const RulesContext mp;
    const GameRules r = default_rules(mp);
    CHECK(r.enemy_nations == kEnemyGermany);
    CHECK(r.style == FightStyle::Mixed);
    CHECK(r.waves == WaveScaling::Standard);
    CHECK(r.friendly_fire == FriendlyFire::All);
    CHECK(r.penalty == Penalty::None);
    CHECK(r.enemy_aim == EnemyAim::Loose);
    CHECK(r.player_aim == PlayerAim::User);
    CHECK(r.collisions == Collisions::On);
    CHECK(r.life == LifeRule::TimeDelay);
    CHECK(r.delay_s == 10);
    CHECK(r.runway_time_s == 30);
    CHECK(r.runway == RunwayUsage::Cooldown);
    CHECK(r.return_window_s == 30);
    CHECK(r.cooldown_s == 120);
    CHECK(r.sos == SosRule::EveryWave);
    CHECK(r.voting == SosVoting::Democratic);
    CHECK(r.vote_s == 15);
    CHECK(r.sos_window_s == 30);
    CHECK(r.points == PointsRule::Shared);
    CHECK(r.banks == BanksRule::Individual);
    CHECK(r.multiplier == MultiplierRule::Timed);
    CHECK(r.mult_timer_s == 20);
    CHECK_FALSE(rules_red(mp, r));
    // The timed rules are what the tuning keys they replace were (#361, step 2): Delay 10 s
    // (mp.respawn_s), Runway Time 30 s (mp.base_s), Vote Timer 15 s (mp.sos_confirm_s), Runway
    // Cooldown 2 min (base.closed_s), Mult. Timer 20 s (score.chain_window_s, still the chain's own
    // default), and Training keeps today's 2 min.
    CHECK(static_cast<float>(r.mult_timer_s) == ScoreParams{}.chain_window_s);
    CHECK(static_cast<float>(r.cooldown_s) == kTrainingRunwayS);
    // A slot's German pilot fights both Allied nations by default (owner).
    CHECK(default_rules(single()).enemy_nations == (kEnemyUS | kEnemyUK));
    CHECK_FALSE(rules_red(single(), default_rules(single())));
    CHECK_FALSE(rules_red(single(true), default_rules(single(true))));
}

TEST_CASE("The page has the three sections in the spec's order, RESET TO DEFAULTS above BACK") {
    const RulesContext mp;
    const std::vector<RuleLine> lines = rules_lines(mp, GameRules{});
    std::vector<std::string> labels;
    for (const RuleLine& l : lines) {
        labels.push_back(l.label);
    }
    CHECK(labels == std::vector<std::string>{"GAMEPLAY",
                                             "ENEMY NATION(S)",
                                             "UNITED STATES",
                                             "GERMANY",
                                             "UNITED KINGDOM",
                                             "ENEMY FIGHTING STYLE",
                                             "WAVE SCALING",
                                             "FRIENDLY FIRE",
                                             "PENALTY",
                                             "ENEMY AIMING TOLERANCE",
                                             "PLAYER AIMING TOLERANCE",
                                             "COLLISIONS",
                                             "", // a blank line between the sections (owner)
                                             "SPAWNING AND BASE",
                                             "LIFE RULE",
                                             "DELAY",
                                             "RUNWAY TIME",
                                             "RUNWAY USAGE",
                                             "RETURN WINDOW",
                                             "RUNWAY COOLDOWN",
                                             "SOS",
                                             "SOS VOTING",
                                             "VOTE TIMER",
                                             "SOS WINDOW",
                                             "",
                                             "POINTS AND SCORING",
                                             "POINTS",
                                             "BANKS",
                                             "MULTIPLIER",
                                             "MULT. TIMER",
                                             "RESET TO DEFAULTS",
                                             "BACK"});
    // The ticks and the sub-rows sit indented.
    CHECK(find(lines, RuleId::EnemyGermany)->kind == RuleKind::Tick);
    CHECK(find(lines, RuleId::EnemyGermany)->value == "X");
    CHECK(find(lines, RuleId::EnemyUS)->value.empty());
    for (RuleId id : {RuleId::Penalty, RuleId::Delay, RuleId::ReturnWindow, RuleId::Cooldown,
                      RuleId::VoteTimer, RuleId::MultTimer}) {
        CAPTURE(static_cast<int>(id));
        CHECK(find(lines, id)->sub);
    }
    CHECK_FALSE(find(lines, RuleId::SosWindow)->sub);
    // Values as the spec writes them.
    CHECK(find(lines, RuleId::Cooldown)->value == "2 MIN");
    CHECK(find(lines, RuleId::Waves)->value == "1:1");
    GameRules r;
    r.return_window_s = 90;
    r.cooldown_s = 150;
    CHECK(find(rules_lines(mp, r), RuleId::ReturnWindow)->value == "1.5 MIN");
    CHECK(find(rules_lines(mp, r), RuleId::Cooldown)->value == "2.5 MIN");
    // A player reading the host's rules has only BACK.
    RulesContext guest;
    guest.read_only = true;
    const std::vector<RuleLine> read = rules_lines(guest, GameRules{});
    CHECK(find(read, RuleId::Reset) == nullptr);
    CHECK(read.back().id == RuleId::Back);
}

TEST_CASE("A row that applies only to some of its parent's choices is greyed, or Delay hidden") {
    const RulesContext mp;
    GameRules r;
    CHECK_FALSE(greyed(mp, r, RuleId::Penalty));
    r.friendly_fire = FriendlyFire::None;
    CHECK(greyed(mp, r, RuleId::Penalty));

    r = {};
    CHECK(find(rules_lines(mp, r), RuleId::Delay) != nullptr);
    for (LifeRule l : {LifeRule::Permadeath, LifeRule::WaveClear, LifeRule::Instant}) {
        r.life = l;
        CHECK(find(rules_lines(mp, r), RuleId::Delay) == nullptr); // shown only under Time Delay
    }

    r = {};
    CHECK_FALSE(greyed(mp, r, RuleId::Cooldown));
    r.runway = RunwayUsage::Once;
    CHECK(greyed(mp, r, RuleId::Cooldown));
    CHECK_FALSE(greyed(mp, r, RuleId::ReturnWindow));
    CHECK_FALSE(greyed(mp, r, RuleId::Sos));
    r.runway = RunwayUsage::Open; // nothing for an SOS to open (owner)
    for (RuleId id : {RuleId::ReturnWindow, RuleId::Cooldown, RuleId::Sos, RuleId::Voting,
                      RuleId::VoteTimer, RuleId::SosWindow}) {
        CAPTURE(static_cast<int>(id));
        CHECK(greyed(mp, r, id));
    }

    r = {};
    r.sos = SosRule::Disabled;
    CHECK(greyed(mp, r, RuleId::Voting));
    CHECK(greyed(mp, r, RuleId::VoteTimer)); // under a greyed parent
    CHECK(greyed(mp, r, RuleId::SosWindow));
    r = {};
    r.voting = SosVoting::Open;
    CHECK(greyed(mp, r, RuleId::VoteTimer));
    CHECK_FALSE(greyed(mp, r, RuleId::SosWindow));

    r = {};
    CHECK_FALSE(greyed(mp, r, RuleId::MultTimer));
    r.multiplier = MultiplierRule::PerWave;
    CHECK(greyed(mp, r, RuleId::MultTimer));

    // A greyed row is never lit.
    const std::vector<RuleLine> lines = rules_lines(mp, r);
    CHECK_FALSE(line_choosable(*find(lines, RuleId::MultTimer)));
    CHECK_FALSE(line_choosable(lines.front())); // a heading
    CHECK_FALSE(line_choosable(*find(lines, RuleId::EnemyNations)));
    CHECK(line_choosable(*find(lines, RuleId::EnemyUS)));
}

TEST_CASE("Red-Settings: each easier choice of the spec's table is red, and no other") {
    const RulesContext mp;
    GameRules r;
    const auto only = [&](RuleId id) { // exactly this line red
        const std::vector<RuleLine> lines = rules_lines(mp, r);
        for (const RuleLine& l : lines) {
            CAPTURE(l.label);
            CHECK(l.red == (l.id == id));
        }
        CHECK(rules_red(mp, r));
    };

    r = {};
    r.waves = WaveScaling::Quarter;
    only(RuleId::Waves);
    r.waves = WaveScaling::Half;
    only(RuleId::Waves);
    r.waves = WaveScaling::Double;
    CHECK_FALSE(rules_red(mp, r));

    r = {};
    r.enemy_aim = EnemyAim::Tight; // the enemy misses more: easier
    only(RuleId::EnemyAim);

    r = {};
    r.collisions = Collisions::Off;
    only(RuleId::Collisions);
    r.collisions = Collisions::EnemiesOnly;
    only(RuleId::Collisions);

    r = {};
    r.runway = RunwayUsage::Open;
    only(RuleId::Runway); // and its greyed SOS rows aren't red
    r = {};
    r.runway = RunwayUsage::Once;
    CHECK_FALSE(rules_red(mp, r));
    r = {};
    r.cooldown_s = 90;
    only(RuleId::Cooldown);
    r.cooldown_s = 150;
    CHECK_FALSE(rules_red(mp, r));
    r.runway = RunwayUsage::Once; // a short cooldown under Once doesn't apply
    r.cooldown_s = 30;
    CHECK_FALSE(rules_red(mp, r));

    r = {};
    r.sos = SosRule::Unlimited;
    only(RuleId::Sos);
    for (SosRule s : {SosRule::Disabled, SosRule::OncePerGame, SosRule::OncePerPlayer}) {
        r.sos = s;
        CHECK_FALSE(rules_red(mp, r));
    }

    r = {};
    r.player_aim = PlayerAim::None;
    only(RuleId::PlayerAim);
    for (PlayerAim a : {PlayerAim::Loose, PlayerAim::Tight}) {
        r.player_aim = a;
        CHECK_FALSE(rules_red(mp, r));
    }

    r = {};
    r.life = LifeRule::Instant;
    only(RuleId::Life);
    r.life = LifeRule::TimeDelay;
    r.delay_s = 5;
    only(RuleId::Delay);
    r.delay_s = 15;
    CHECK_FALSE(rules_red(mp, r));
    r.life = LifeRule::Permadeath;
    CHECK_FALSE(rules_red(mp, r));
    r.life = LifeRule::WaveClear;
    CHECK_FALSE(rules_red(mp, r));

    r = {};
    r.return_window_s = 45;
    only(RuleId::ReturnWindow);
    r.return_window_s = 15;
    CHECK_FALSE(rules_red(mp, r));

    r = {};
    r.voting = SosVoting::Open;
    only(RuleId::Voting);

    r = {};
    r.sos_window_s = 60;
    only(RuleId::SosWindow);
    r.sos_window_s = 15;
    CHECK_FALSE(rules_red(mp, r));

    // A greyed row is never red (owner): Open voting with the SOS disabled.
    r = {};
    r.sos = SosRule::Disabled;
    r.voting = SosVoting::Open;
    r.sos_window_s = 60;
    CHECK_FALSE(rules_red(mp, r));

    // Rows never red, whatever their choice (owner).
    r = {};
    r.enemy_nations = kEnemyUS | kEnemyGermany | kEnemyUK;
    r.style = FightStyle::HitRun;
    r.friendly_fire = FriendlyFire::None;
    r.penalty = Penalty::PlusMinus;
    r.runway_time_s = 60;
    r.vote_s = 30;
    r.points = PointsRule::Individual;
    r.banks = BanksRule::Shared;
    r.multiplier = MultiplierRule::Persistent;
    r.mult_timer_s = 60;
    CHECK_FALSE(rules_red(mp, r));
}

TEST_CASE("Singleplayer's page: its own rows, the other side's nations, Germany fixed for Allies") {
    const RulesContext german = single(false);
    const std::vector<RuleLine> lines = rules_lines(german, default_rules(german));
    for (RuleId id :
         {RuleId::FriendlyFire, RuleId::Penalty, RuleId::PlayerAim, RuleId::Life, RuleId::Delay,
          RuleId::RunwayTime, RuleId::ReturnWindow, RuleId::Voting, RuleId::VoteTimer,
          RuleId::SosWindow, RuleId::Points, RuleId::Banks, RuleId::EnemyGermany}) {
        CAPTURE(static_cast<int>(id));
        CHECK(find(lines, id) == nullptr);
    }
    for (RuleId id :
         {RuleId::EnemyUS, RuleId::EnemyUK, RuleId::Style, RuleId::Waves, RuleId::EnemyAim,
          RuleId::Collisions, RuleId::Runway, RuleId::Cooldown, RuleId::Sos, RuleId::Multiplier,
          RuleId::MultTimer, RuleId::Reset, RuleId::Back}) {
        CAPTURE(static_cast<int>(id));
        CHECK(find(lines, id) != nullptr);
    }
    CHECK(find(lines, RuleId::EnemyUS)->value == "X");
    CHECK(find(lines, RuleId::EnemyUK)->value == "X");

    const RulesContext allied = single(true);
    const std::vector<RuleLine> theirs = rules_lines(allied, default_rules(allied));
    const RuleLine* germany = find(theirs, RuleId::EnemyGermany);
    REQUIRE(germany != nullptr);
    CHECK(germany->fixed);
    CHECK(germany->value == "X");
    CHECK(find(theirs, RuleId::EnemyUS) == nullptr);

    // An older slot's imports can be red there too (owner): Tight, Enemies Only.
    GameRules r = default_rules(german);
    r.collisions = Collisions::EnemiesOnly;
    CHECK(red(german, r, RuleId::Collisions));
    CHECK(rules_red(german, r));
    CHECK_FALSE(rule_hint(german, RuleId::Collisions, r).empty());
}

TEST_CASE("Every line that can be lit says what its choice does") {
    for (const RulesContext& ctx : {RulesContext{}, single(false), single(true)}) {
        GameRules r = default_rules(ctx);
        for (const RuleLine& l : rules_lines(ctx, r)) {
            if (line_choosable(l)) {
                CAPTURE(l.label);
                CHECK_FALSE(rule_hint(ctx, l.id, r).empty());
            }
        }
    }
    // The owner's words, the lit choice's part.
    GameRules r;
    r.waves = WaveScaling::Half;
    CHECK(rule_hint(RulesContext{}, RuleId::Waves, r) == "1:2: half the enemies.");
    r.life = LifeRule::Permadeath;
    CHECK(rule_hint(RulesContext{}, RuleId::Life, r) == "Permadeath: no respawning.");
}

TEST_CASE("The lobby's summary: only what's changed, red flagged, and + N MORE past the panel") {
    CHECK(rules_summary(GameRules{}, 8, 20).size() == 1);
    CHECK(rules_summary(GameRules{}, 8, 20)[0].label == "DEFAULT RULES");

    GameRules r;
    r.waves = WaveScaling::Half;
    r.life = LifeRule::Permadeath; // hides Delay: not a change of its own
    const std::vector<SummaryLine> two = rules_summary(r, 8, 22);
    REQUIRE(two.size() == 2);
    CHECK(two[0].label == "WAVE SCALING");
    CHECK(two[0].value == "1:2");
    CHECK(two[0].red);
    CHECK(two[1].label == "LIFE RULE");
    CHECK(two[1].value == "PERMADEATH");
    CHECK_FALSE(two[1].red);
    // Two spaces at least between them: in 20, PERMADEATH goes under its label.
    const std::vector<SummaryLine> under = rules_summary(r, 8, 20);
    REQUIRE(under.size() == 3);
    CHECK(under[1].label == "LIFE RULE");
    CHECK(under[1].value.empty());
    CHECK(under[2].value == "PERMADEATH");

    // A value too long to sit beside its label goes on the next line.
    r = {};
    r.friendly_fire = FriendlyFire::WeaponsOnly;
    const std::vector<SummaryLine> wrapped = rules_summary(r, 8, 20);
    REQUIRE(wrapped.size() == 2);
    CHECK(wrapped[0].label == "FRIENDLY FIRE");
    CHECK(wrapped[0].value.empty());
    CHECK(wrapped[1].label.empty());
    CHECK(wrapped[1].value == "WEAPONS ONLY");

    // The nations, and a greyed change left out.
    r = {};
    r.enemy_nations = kEnemyGermany | kEnemyUK;
    r.sos = SosRule::Disabled;
    r.voting = SosVoting::Open; // greyed: doesn't apply
    const std::vector<SummaryLine> nations = rules_summary(r, 8, 20);
    REQUIRE(nations.size() == 2);
    CHECK(nations[0].label == "ENEMY");
    CHECK(nations[0].value == "DE + UK");
    CHECK(nations[1].label == "SOS");

    // More than fit.
    r = {};
    r.style = FightStyle::HitRun;
    r.waves = WaveScaling::Double;
    r.enemy_aim = EnemyAim::Tight;
    r.player_aim = PlayerAim::Tight;
    r.life = LifeRule::WaveClear;
    r.runway_time_s = 45;
    r.cooldown_s = 180;
    r.sos = SosRule::OncePerGame;
    r.points = PointsRule::Split;
    r.banks = BanksRule::Shared;
    const std::vector<SummaryLine> many = rules_summary(r, 8, 20);
    REQUIRE(many.size() == 8);
    CHECK(many.back().label == "+ 4 MORE"); // seven lines hold six rules (LIFE RULE takes two)
    for (const SummaryLine& s : many) {
        CHECK(s.label.size() + s.value.size() < 20);
    }
}

TEST_CASE("A sub-row sits closer to its row, and the page keeps the lit line in view") {
    const std::vector<RuleLine> lines = rules_lines(RulesContext{}, GameRules{});
    const auto count = static_cast<int>(lines.size());
    // A gap above each option; a narrower one above a sub-row (owner: closer to its row).
    CHECK(kRuleSubGap < kRuleRowGap);
    CHECK(line_height(*find(lines, RuleId::Waves)) == kRuleLineH);
    CHECK(line_height(*find(lines, RuleId::Penalty)) == kRuleSubLineH);
    CHECK(line_height(*find(lines, RuleId::EnemyUS)) == kRuleSubLineH);
    CHECK(line_text_y(*find(lines, RuleId::Waves)) == kRuleRowGap);
    CHECK(line_text_y(*find(lines, RuleId::Penalty)) == kRuleSubGap);

    // It's longer than the screen (owner: it scrolls).
    const int first = rules_shown(lines, 0, kRulesArea);
    REQUIRE(first < count);
    CHECK(first > kRulesArea / kRuleLineH); // the sub-rows' saving shows more than full rows would
    int used = 0;
    for (int i = 0; i < first; ++i) {
        used += line_height(lines[static_cast<std::size_t>(i)]);
    }
    CHECK(used <= kRulesArea);
    CHECK(used + line_height(lines[static_cast<std::size_t>(first)]) > kRulesArea);
    // With Navigation Tips off the list takes the key line's room: at least as many lines.
    CHECK(rules_area(true) == kRulesArea);
    CHECK(rules_area(false) > rules_area(true));
    CHECK(rules_shown(lines, 0, rules_area(false)) >= first);

    // Every line lit stays in view, and it never scrolls past the end.
    RulesPage p;
    for (int lit = 0; lit < count; ++lit) {
        p.lit = lit;
        rules_keep_visible(p, lines, kRulesArea);
        CAPTURE(lit);
        CHECK(p.top <= lit);
        CHECK(lit < p.top + rules_shown(lines, p.top, kRulesArea));
    }
    CHECK(p.top + rules_shown(lines, p.top, kRulesArea) == count); // the last at the bottom
    p.lit = 0;
    rules_keep_visible(p, lines, kRulesArea);
    CHECK(p.top == 0);
}

TEST_CASE("Bots: the owner's 46 callsigns, and a new bot is a Seasoned Wingman on the host") {
    std::set<std::string> seen;
    for (const char* name : kBotCallsigns) {
        CAPTURE(name);
        CHECK(std::strlen(name) <= 16);
        seen.insert(name);
    }
    CHECK(seen.size() == 46);
    CHECK(seen.count("ORIOLE") == 1);
    CHECK(seen.count("RAVEN") == 1);

    const BotSetup fresh;
    CHECK(fresh.behaviour == BotBehaviour::Wingman);
    CHECK(fresh.skill == BotSkill::Seasoned);
    CHECK(fresh.copies == 0);
    CHECK(flies_wing(BotBehaviour::Wingman));
    CHECK(flies_wing(BotBehaviour::WingmanThenHunter));
    CHECK_FALSE(flies_wing(BotBehaviour::Hunter));
    CHECK_FALSE(bot_behaviour_open(BotBehaviour::BomberHunter)); // until bombers are back
    CHECK(bot_behaviour_open(BotBehaviour::Hunter));
    CHECK(std::string(bot_behaviour_name(BotBehaviour::WingmanThenHunter)) ==
          "WINGMAN, THEN HUNTER");
    for (int s = 0; s < kBotSkills; ++s) {
        CHECK_FALSE(bot_skill_hint(static_cast<BotSkill>(s)).empty());
    }
}

TEST_CASE("The mock-ups' bot samples: bots and a free seat in the lobby, bots blank on the board") {
    const MpSample m = mp_sample_for(MpScreen::LobbyBots);
    const auto bots = std::count_if(m.players.begin(), m.players.end(),
                                    [](const LobbyPlayer& p) { return p.bot; });
    CHECK(bots == 2);
    CHECK(std::any_of(m.players.begin(), m.players.end(),
                      [](const LobbyPlayer& p) { return p.empty; }));
    for (const LobbyPlayer& p : m.players) {
        if (p.bot) {
            CHECK(p.ready); // always Ready (owner)
        }
    }
    // Today's lobby shot stays as it was: no bots, no free seat between players.
    const MpSample today = mp_sample_for(MpScreen::Lobby);
    CHECK(std::none_of(today.players.begin(), today.players.end(),
                       [](const LobbyPlayer& p) { return p.bot || p.empty; }));
    CHECK(today.rules == GameRules{});
    // The page's samples light a line that can be lit, and show it.
    for (MpScreen s :
         {MpScreen::Rules, MpScreen::RulesMid, MpScreen::RulesEnd, MpScreen::RulesGuest}) {
        const MpSample page = mp_sample_for(s);
        RulesContext ctx;
        ctx.read_only = page.rules_read_only;
        const std::vector<RuleLine> lines = rules_lines(ctx, page.rules);
        CAPTURE(static_cast<int>(s));
        REQUIRE(page.rules_page.lit < static_cast<int>(lines.size()));
        CHECK(line_choosable(lines[static_cast<std::size_t>(page.rules_page.lit)]));
        CHECK(page.rules_page.lit >= page.rules_page.top);
        CHECK(page.rules_page.lit <
              page.rules_page.top + rules_shown(lines, page.rules_page.top, kRulesArea));
    }
}
