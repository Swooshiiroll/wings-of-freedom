#include "core/game_rules.hpp"

#include <algorithm>
#include <span>
#include <utility>

namespace wof {
namespace {

const char* style_name(FightStyle s) noexcept {
    switch (s) {
    case FightStyle::TurnFight:
        return "TURN-FIGHT";
    case FightStyle::ClimbDive:
        return "CLIMB & DIVE";
    case FightStyle::HitRun:
        return "HIT & RUN";
    case FightStyle::Mixed:
        return "MIXED";
    }
    return "?";
}

const char* waves_name(WaveScaling w) noexcept {
    switch (w) {
    case WaveScaling::Quarter:
        return "1:4";
    case WaveScaling::Half:
        return "1:2";
    case WaveScaling::Standard:
        return "1:1";
    case WaveScaling::Double:
        return "2:1";
    }
    return "?";
}

const char* friendly_fire_name(FriendlyFire f) noexcept {
    switch (f) {
    case FriendlyFire::None:
        return "NONE";
    case FriendlyFire::CollisionsOnly:
        return "COLLISIONS ONLY";
    case FriendlyFire::WeaponsOnly:
        return "WEAPONS ONLY";
    case FriendlyFire::All:
        return "ALL";
    }
    return "?";
}

const char* penalty_name(Penalty p) noexcept {
    switch (p) {
    case Penalty::OneOne:
        return "1:1";
    case Penalty::PlusMinus:
        return "+1:-1";
    case Penalty::None:
        return "NONE";
    }
    return "?";
}

const char* enemy_aim_name(EnemyAim a) noexcept {
    return a == EnemyAim::Tight ? "TIGHT" : "LOOSE";
}

const char* player_aim_name(PlayerAim a) noexcept {
    switch (a) {
    case PlayerAim::None:
        return "NONE";
    case PlayerAim::Loose:
        return "LOOSE";
    case PlayerAim::Tight:
        return "TIGHT";
    case PlayerAim::User:
        return "USER";
    }
    return "?";
}

const char* collisions_name(Collisions c) noexcept {
    switch (c) {
    case Collisions::Off:
        return "OFF";
    case Collisions::EnemiesOnly:
        return "ENEMIES ONLY";
    case Collisions::On:
        return "ON";
    }
    return "?";
}

const char* life_name(LifeRule l) noexcept {
    switch (l) {
    case LifeRule::Permadeath:
        return "PERMADEATH";
    case LifeRule::WaveClear:
        return "WAVE CLEAR";
    case LifeRule::TimeDelay:
        return "TIME DELAY";
    case LifeRule::Instant:
        return "INSTANT";
    }
    return "?";
}

const char* runway_name(RunwayUsage u) noexcept {
    switch (u) {
    case RunwayUsage::Once:
        return "ONCE";
    case RunwayUsage::Cooldown:
        return "COOLDOWN";
    case RunwayUsage::Open:
        return "OPEN";
    }
    return "?";
}

const char* sos_name(SosRule s) noexcept {
    switch (s) {
    case SosRule::Disabled:
        return "DISABLED";
    case SosRule::OncePerGame:
        return "ONCE PER GAME";
    case SosRule::OncePerPlayer:
        return "ONCE PER PLAYER";
    case SosRule::EveryWave:
        return "EVERY WAVE";
    case SosRule::Unlimited:
        return "UNLIMITED";
    }
    return "?";
}

const char* voting_name(SosVoting v) noexcept {
    return v == SosVoting::Open ? "OPEN" : "DEMOCRATIC";
}

const char* points_name(PointsRule p) noexcept {
    switch (p) {
    case PointsRule::Individual:
        return "INDIVIDUAL";
    case PointsRule::Split:
        return "SPLIT";
    case PointsRule::Shared:
        return "SHARED";
    }
    return "?";
}

const char* banks_name(BanksRule b) noexcept {
    return b == BanksRule::Shared ? "SHARED" : "INDIVIDUAL";
}

const char* multiplier_name(MultiplierRule m) noexcept {
    switch (m) {
    case MultiplierRule::Timed:
        return "TIMED";
    case MultiplierRule::PerWave:
        return "PER WAVE";
    case MultiplierRule::Persistent:
        return "PERSISTENT";
    }
    return "?";
}

std::string seconds(int s) {
    return std::to_string(s) + " S";
}

// The rows the spec gives in minutes past one: 1 MIN, 1.5 MIN.
std::string minutes(int s) {
    if (s < 60 || s % 30 != 0) {
        return seconds(s);
    }
    return std::to_string(s / 60) + (s % 60 != 0 ? ".5" : "") + " MIN";
}

// The nations ticked, for the summary: one by its name, more by their tags.
std::string nations_value(std::uint8_t nations) {
    const int count = ((nations & kEnemyUS) != 0) + ((nations & kEnemyGermany) != 0) +
                      ((nations & kEnemyUK) != 0) + ((nations & kEnemyJapan) != 0);
    if (count == 1) {
        return (nations & kEnemyUS) != 0        ? "UNITED STATES"
               : (nations & kEnemyGermany) != 0 ? "GERMANY"
               : (nations & kEnemyUK) != 0      ? "UNITED KINGDOM"
                                                : "JAPAN";
    }
    std::string out;
    const auto add = [&](std::uint8_t bit, const char* tag) {
        if ((nations & bit) != 0) {
            out += (out.empty() ? "" : " + ") + std::string(tag);
        }
    };
    add(kEnemyUS, "US");
    add(kEnemyGermany, "DE");
    add(kEnemyUK, "UK");
    add(kEnemyJapan, "JP");
    return out;
}

// The summary's label for a rule: the page's, shortened where the lobby's panel is too narrow.
std::string short_label(const RuleLine& l) {
    switch (l.id) {
    case RuleId::Style:
        return "STYLE";
    case RuleId::EnemyAim:
        return "ENEMY AIM";
    case RuleId::PlayerAim:
        return "PLAYER AIM";
    case RuleId::Cooldown:
        return "COOLDOWN";
    default:
        return l.label;
    }
}

} // namespace

HeightRule enemy_height_rule(const GameRules& r) noexcept {
    return r.enemy_aim == EnemyAim::Tight ? HeightRule::Strict : HeightRule::Forgiving;
}

std::optional<HeightRule> forced_player_rule(const GameRules& r) noexcept {
    switch (r.player_aim) {
    case PlayerAim::None:
        return HeightRule::AutoAim;
    case PlayerAim::Loose:
        return HeightRule::Forgiving;
    case PlayerAim::Tight:
        return HeightRule::Strict;
    case PlayerAim::User:
        break;
    }
    return std::nullopt;
}

bool teammates_hit(const GameRules& r) noexcept {
    return r.friendly_fire == FriendlyFire::WeaponsOnly || r.friendly_fire == FriendlyFire::All;
}

bool teammates_collide(const GameRules& r) noexcept {
    return r.friendly_fire == FriendlyFire::CollisionsOnly || r.friendly_fire == FriendlyFire::All;
}

std::uint8_t enemy_bit(Nation n) noexcept {
    switch (n) {
    case Nation::US:
        return kEnemyUS;
    case Nation::Germany:
        return kEnemyGermany;
    case Nation::UK:
        return kEnemyUK;
    case Nation::Japan:
        return kEnemyJapan;
    default:
        return 0;
    }
}

bool rules_valid(const GameRules& r) noexcept {
    const auto one_of = [](int v, std::span<const int> choices) {
        return std::find(choices.begin(), choices.end(), v) != choices.end();
    };
    return r.enemy_nations != 0 && (r.enemy_nations & ~kEnemyAll) == 0 &&
           one_of(r.delay_s, kDelayChoices) && one_of(r.runway_time_s, kRunwayTimeChoices) &&
           one_of(r.return_window_s, kReturnWindowChoices) &&
           one_of(r.cooldown_s, kCooldownChoices) && one_of(r.vote_s, kVoteChoices) &&
           one_of(r.sos_window_s, kSosWindowChoices) && one_of(r.mult_timer_s, kMultTimerChoices);
}

std::vector<Nation> ticked_nations(const GameRules& r) {
    std::vector<Nation> out;
    for (const Nation n : kRosterNations) {
        if ((r.enemy_nations & enemy_bit(n)) != 0) {
            out.push_back(n);
        }
    }
    if (out.empty()) {
        out.push_back(Nation::Germany); // one always stays ticked
    }
    return out;
}

float wave_factor(WaveScaling w) noexcept {
    switch (w) {
    case WaveScaling::Quarter:
        return 0.25f;
    case WaveScaling::Half:
        return 0.5f;
    case WaveScaling::Standard:
        return 1.0f;
    case WaveScaling::Double:
        return 2.0f;
    }
    return 1.0f;
}

EnemyAim enemy_aim_of(HeightRule old) noexcept {
    return old == HeightRule::Strict ? EnemyAim::Tight : EnemyAim::Loose;
}

Collisions collisions_of(bool mid_air_on) noexcept {
    return mid_air_on ? Collisions::On : Collisions::EnemiesOnly;
}

FriendlyFire friendly_fire_of(bool on) noexcept {
    return on ? FriendlyFire::All : FriendlyFire::None;
}

Penalty penalty_of(bool on) noexcept {
    return on ? Penalty::OneOne : Penalty::None;
}

bool runway_changeable(const RulesContext& ctx) noexcept {
    return ctx.read_only && (!ctx.multiplayer || ctx.host_locked);
}

bool rule_changeable(const RulesContext& ctx, RuleId id) noexcept {
    return !ctx.read_only ||
           (runway_changeable(ctx) &&
            (id == RuleId::Runway || id == RuleId::ReturnWindow || id == RuleId::Cooldown));
}

GameRules with_runway(const GameRules& kept, const GameRules& page) noexcept {
    GameRules r = kept;
    r.runway = page.runway;
    r.return_window_s = page.return_window_s;
    r.cooldown_s = page.cooldown_s;
    return r;
}

std::uint8_t page_nations(const RulesContext& ctx) noexcept {
    if (ctx.multiplayer) {
        return kEnemyAll;
    }
    return static_cast<std::uint8_t>(ctx.allied_pilot ? kEnemyGermany | kEnemyJapan
                                                      : kEnemyUS | kEnemyUK);
}

std::uint8_t page_ticks(const RulesContext& ctx, const GameRules& r) noexcept {
    const std::uint8_t all = page_nations(ctx);
    const auto on = static_cast<std::uint8_t>(r.enemy_nations & all);
    return on != 0 ? on : all;
}

GameRules default_rules(const RulesContext& ctx) noexcept {
    GameRules r;
    if (!ctx.multiplayer) {
        r.enemy_nations = kEnemyAll; // a slot's pilots fight every nation of the other side
    }
    return r;
}

std::vector<RuleLine> rules_lines(const RulesContext& ctx, const GameRules& r) {
    std::vector<RuleLine> out;
    const bool mp = ctx.multiplayer;
    // A section's heading, with a blank line above it after the first (owner, 2026-12-14).
    const auto heading = [&](RuleId id, const char* label) {
        if (!out.empty()) {
            RuleLine gap;
            gap.kind = RuleKind::Space;
            gap.id = id;
            out.push_back(std::move(gap));
        }
        RuleLine l;
        l.kind = RuleKind::Heading;
        l.id = id;
        l.label = label;
        out.push_back(std::move(l));
    };
    const auto row = [&](RuleId id, const char* label, std::string value, bool sub = false,
                         bool greyed = false) {
        RuleLine l;
        l.kind = RuleKind::Row;
        l.id = id;
        l.label = label;
        l.value = std::move(value);
        l.sub = sub;
        l.greyed = greyed;
        out.push_back(std::move(l));
    };
    const auto tick = [&](RuleId id, const char* label, std::uint8_t bit) {
        RuleLine l;
        l.kind = RuleKind::Tick;
        l.id = id;
        l.label = label;
        l.value = (page_ticks(ctx, r) & bit) != 0 ? "X" : "";
        l.sub = true;
        out.push_back(std::move(l));
    };

    heading(RuleId::Gameplay, "GAMEPLAY");
    {
        RuleLine group;
        group.kind = RuleKind::Group;
        group.id = RuleId::EnemyNations;
        group.label = "ENEMY NATION(S)";
        out.push_back(std::move(group));
    }
    if (mp) {
        tick(RuleId::EnemyUS, "UNITED STATES", kEnemyUS);
        tick(RuleId::EnemyGermany, "GERMANY", kEnemyGermany);
        tick(RuleId::EnemyUK, "UNITED KINGDOM", kEnemyUK);
        tick(RuleId::EnemyJapan, "JAPAN", kEnemyJapan);
    } else if (ctx.allied_pilot) {
        tick(RuleId::EnemyGermany, "GERMANY", kEnemyGermany);
        tick(RuleId::EnemyJapan, "JAPAN", kEnemyJapan);
    } else { // an Axis pilot: only the other side's nations
        tick(RuleId::EnemyUS, "UNITED STATES", kEnemyUS);
        tick(RuleId::EnemyUK, "UNITED KINGDOM", kEnemyUK);
    }
    row(RuleId::Style, "ENEMY FIGHTING STYLE", style_name(r.style));
    row(RuleId::Waves, "WAVE SCALING", waves_name(r.waves));
    if (mp) {
        row(RuleId::FriendlyFire, "FRIENDLY FIRE", friendly_fire_name(r.friendly_fire));
        row(RuleId::Penalty, "PENALTY", penalty_name(r.penalty), true,
            r.friendly_fire == FriendlyFire::None);
    }
    row(RuleId::EnemyAim, "ENEMY AIMING TOLERANCE", enemy_aim_name(r.enemy_aim));
    if (mp) {
        row(RuleId::PlayerAim, "PLAYER AIMING TOLERANCE", player_aim_name(r.player_aim));
    }
    row(RuleId::Collisions, "COLLISIONS", collisions_name(r.collisions));

    heading(RuleId::Spawning, "SPAWNING AND BASE");
    const bool open = r.runway == RunwayUsage::Open;
    if (mp) {
        row(RuleId::Life, "LIFE RULE", life_name(r.life));
        if (r.life == LifeRule::TimeDelay) { // shown only under Time Delay (owner)
            row(RuleId::Delay, "DELAY", seconds(r.delay_s), true);
        }
        row(RuleId::RunwayTime, "RUNWAY TIME", seconds(r.runway_time_s));
    }
    row(RuleId::Runway, "RUNWAY USAGE", runway_name(r.runway));
    if (mp) {
        row(RuleId::ReturnWindow, "RETURN WINDOW", minutes(r.return_window_s), true, open);
    }
    row(RuleId::Cooldown, "RUNWAY COOLDOWN", minutes(r.cooldown_s), true,
        r.runway != RunwayUsage::Cooldown);
    row(RuleId::Sos, "SOS", sos_name(r.sos), false, open);
    if (mp) {
        const bool no_sos = open || r.sos == SosRule::Disabled;
        row(RuleId::Voting, "SOS VOTING", voting_name(r.voting), false, no_sos);
        // Under a greyed SOS Voting it doesn't apply either.
        row(RuleId::VoteTimer, "VOTE TIMER", seconds(r.vote_s), true,
            no_sos || r.voting == SosVoting::Open);
        row(RuleId::SosWindow, "SOS WINDOW", minutes(r.sos_window_s), false, no_sos);
    }

    heading(RuleId::Scoring, "POINTS AND SCORING");
    if (mp) {
        row(RuleId::Points, "POINTS", points_name(r.points));
        row(RuleId::Banks, "BANKS", banks_name(r.banks));
    }
    row(RuleId::Multiplier, "MULTIPLIER", multiplier_name(r.multiplier));
    row(RuleId::MultTimer, "MULT. TIMER", seconds(r.mult_timer_s), true,
        r.multiplier != MultiplierRule::Timed);

    const auto button = [&](RuleId id, const char* label) {
        RuleLine l;
        l.kind = RuleKind::Button;
        l.id = id;
        l.label = label;
        out.push_back(std::move(l));
    };
    if (!ctx.read_only) {
        button(RuleId::Reset, "RESET TO DEFAULTS"); // above Back (owner)
    }
    button(RuleId::Back, "BACK");
    return out;
}

bool line_choosable(const RuleLine& l) noexcept {
    return (l.kind == RuleKind::Row || l.kind == RuleKind::Tick || l.kind == RuleKind::Button) &&
           !l.greyed;
}

int line_of(const std::vector<RuleLine>& lines, RuleId id) noexcept {
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].id == id && lines[i].kind != RuleKind::Heading &&
            lines[i].kind != RuleKind::Space) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

std::string rule_hint(const RulesContext& ctx, RuleId id, const GameRules& r) {
    const bool mp = ctx.multiplayer;
    switch (id) {
    case RuleId::EnemyNations:
    case RuleId::EnemyUS:
    case RuleId::EnemyGermany:
    case RuleId::EnemyUK:
    case RuleId::EnemyJapan:
        if (mp) {
            return "Each enemy fighter and flak gun picks one of the nations ticked. One always "
                   "stays ticked.";
        }
        return "Each run fights one of the nations ticked, picked at random. One always stays "
               "ticked.";
    case RuleId::Style:
        switch (r.style) {
        case FightStyle::TurnFight:
            return "Turn-Fight: every enemy fighter turns and fights.";
        case FightStyle::ClimbDive:
            return "Climb & Dive: every enemy fighter dives on its target and climbs away.";
        case FightStyle::HitRun:
            return "Hit & Run: every enemy fighter attacks head-on and runs.";
        case FightStyle::Mixed:
            return "Mixed: each enemy fighter picks a style at random.";
        }
        return "";
    case RuleId::Waves: // the owner's words, the lit choice's part
        switch (r.waves) {
        case WaveScaling::Quarter:
            return "1:4: a quarter of the enemies.";
        case WaveScaling::Half:
            return "1:2: half the enemies.";
        case WaveScaling::Standard:
            return "1:1: standard scaling.";
        case WaveScaling::Double:
            return "2:1: double the enemies.";
        }
        return "";
    case RuleId::FriendlyFire:
        switch (r.friendly_fire) {
        case FriendlyFire::None:
            return "None: teammates' weapons and planes pass through each other.";
        case FriendlyFire::CollisionsOnly:
            return "Collisions Only: teammates can collide; their weapons pass through.";
        case FriendlyFire::WeaponsOnly:
            return "Weapons Only: teammates' rounds and bombs hit; their planes pass through.";
        case FriendlyFire::All:
            return "All: teammates' weapons hit each other, and they can collide.";
        }
        return "";
    case RuleId::Penalty:
        switch (r.penalty) {
        case Penalty::OneOne:
            return "1:1: the guilty party is docked the points the victim lost.";
        case Penalty::PlusMinus:
            return "+1:-1: the victim keeps their points, and takes up to the points they would "
                   "have lost from the guilty party.";
        case Penalty::None:
            return "None: the victim keeps their points and multiplier, and the guilty party "
                   "loses none.";
        }
        return "";
    case RuleId::EnemyAim:
        return r.enemy_aim == EnemyAim::Tight
                   ? "Tight: the enemy's rounds must match your height closely, so they miss more."
                   : "Loose: the enemy's rounds hit within a wide band of your height.";
    case RuleId::PlayerAim:
        switch (r.player_aim) {
        case PlayerAim::None:
            return "None: every player's rounds aim themselves at the target's height (auto-aim).";
        case PlayerAim::Loose:
            return "Loose: every player's rounds hit within a wide band of height.";
        case PlayerAim::Tight:
            return "Tight: every player's rounds must match the target's height closely.";
        case PlayerAim::User:
            return "User: each player's own Aiming Tolerance, in Options > Gameplay.";
        }
        return "";
    case RuleId::Collisions:
        switch (r.collisions) {
        case Collisions::Off:
            return "Off: nothing collides with an enemy, and enemies pass through each other.";
        case Collisions::EnemiesOnly:
            return "Enemies Only: enemies collide with each other, and nothing else does with "
                   "them.";
        case Collisions::On:
            return mp ? "On: players and bots collide with enemies too."
                      : "On: you collide with enemies too.";
        }
        return "";
    case RuleId::Life:
        switch (r.life) {
        case LifeRule::Permadeath:
            return "Permadeath: no respawning.";
        case LifeRule::WaveClear:
            return "Wave Clear: respawn when the wave ends.";
        case LifeRule::TimeDelay:
            return "Time Delay: respawn after an amount of time.";
        case LifeRule::Instant:
            return "Instant: respawn immediately.";
        }
        return "";
    case RuleId::Delay:
        return "How long after the crash a plane takes off again.";
    case RuleId::RunwayTime:
        return "How long a plane stays at base after a landing, before it's back in the air.";
    case RuleId::Runway:
        switch (r.runway) {
        case RunwayUsage::Once:
            return "Once: one use per wave.";
        case RunwayUsage::Cooldown:
            return "Cooldown: the runway reopens with time.";
        case RunwayUsage::Open:
            return "Open: the runway is always usable.";
        }
        return "";
    case RuleId::ReturnWindow:
        return "How long players have to land after the first player lands.";
    case RuleId::Cooldown:
        return mp ? "How long the runway stays shut after the last plane takes off."
                  : "How long the runway stays shut after you take off.";
    case RuleId::Sos:
        switch (r.sos) {
        case SosRule::Disabled:
            return "Disabled: no SOS.";
        case SosRule::OncePerGame:
            return mp ? "Once per Game: one SOS for the team, the whole game."
                      : "Once per Game: one SOS for the whole run.";
        case SosRule::OncePerPlayer:
            return "Once per Player: one SOS for each player, the whole game.";
        case SosRule::EveryWave:
            return mp ? "Every Wave: one SOS for the team each wave."
                      : "Every Wave: one SOS each wave.";
        case SosRule::Unlimited:
            return "Unlimited: an SOS any time the runway is shut.";
        }
        return "";
    case RuleId::Voting:
        return r.voting == SosVoting::Open ? "Open: the SOS is called when anyone calls it."
                                           : "Democratic: all players must confirm the SOS.";
    case RuleId::VoteTimer:
        return "How long the others have to confirm an SOS before the call lapses.";
    case RuleId::SosWindow:
        return "How long players have to land after the first player lands under the SOS.";
    case RuleId::Points:
        switch (r.points) {
        case PointsRule::Individual:
            return "Individual: players earn their own points.";
        case PointsRule::Split:
            return "Split: points earned are split between players.";
        case PointsRule::Shared:
            return "Shared: all players earn full points.";
        }
        return "";
    case RuleId::Banks:
        return r.banks == BanksRule::Shared ? "Shared: players bank points into a shared pool."
                                            : "Individual: points are banked by each player.";
    case RuleId::Multiplier:
        switch (r.multiplier) {
        case MultiplierRule::Timed:
            return "Timed: the multiplier climbs with kills within a time frame; each kill resets "
                   "the timer.";
        case MultiplierRule::PerWave:
            return "Per Wave: the multiplier resets when the wave ends.";
        case MultiplierRule::Persistent:
            return mp ? "Persistent: the multiplier climbs until a player is shot down."
                      : "Persistent: the multiplier climbs until you land or are shot down.";
        }
        return "";
    case RuleId::MultTimer:
        return "How soon after a kill the next must come to raise the multiplier.";
    case RuleId::Reset:
        return "Every rule back to its default.";
    case RuleId::Back:
        return !mp               ? "Back to the plane screen."
               : ctx.host_locked ? "Rules are locked, except Runway Usage. Back to the lobby."
               : ctx.read_only   ? "The host sets the rules. Back to the lobby."
                                 : "Back to the lobby.";
    case RuleId::Gameplay:
    case RuleId::Spawning:
    case RuleId::Scoring:
        return "";
    }
    return "";
}

std::vector<SummaryLine> rules_summary(const GameRules& r, std::size_t lines, std::size_t chars) {
    const RulesContext mp;
    const GameRules defaults = default_rules(mp);
    const std::vector<RuleLine> now = rules_lines(mp, r);
    const std::vector<RuleLine> before = rules_lines(mp, defaults);

    // Each changed rule as its one or two lines: two spaces at least between label and value.
    std::vector<std::vector<SummaryLine>> entries;
    const auto add = [&](std::string label, std::string value) {
        if (label.size() + 2 + value.size() <= chars) {
            entries.push_back({{std::move(label), std::move(value)}});
        } else { // the value on its own line
            entries.push_back({{std::move(label), ""}, {"", std::move(value)}});
        }
    };
    if (r.enemy_nations != defaults.enemy_nations) {
        add("ENEMY", nations_value(r.enemy_nations));
    }
    for (const RuleLine& l : now) {
        if (l.kind != RuleKind::Row || l.greyed) { // a rule that doesn't apply isn't one played
            continue;
        }
        const int was = line_of(before, l.id);
        if (was >= 0 && before[static_cast<std::size_t>(was)].value == l.value) {
            continue;
        }
        add(short_label(l), l.value);
    }

    if (lines == 0) {
        return {};
    }
    if (entries.empty()) {
        return {{"DEFAULT RULES", ""}};
    }
    std::vector<SummaryLine> out;
    std::size_t taken = 0;
    std::size_t total = 0;
    for (const auto& e : entries) {
        total += e.size();
    }
    if (total <= lines) {
        for (const auto& e : entries) {
            out.insert(out.end(), e.begin(), e.end());
        }
        return out;
    }
    // Leave the last line for + N MORE.
    for (const auto& e : entries) {
        if (out.size() + e.size() > lines - 1) {
            break;
        }
        out.insert(out.end(), e.begin(), e.end());
        ++taken;
    }
    out.push_back({"+ " + std::to_string(entries.size() - taken) + " MORE", ""});
    return out;
}

int line_height(const RuleLine& l) noexcept {
    return l.sub ? kRuleSubLineH : kRuleLineH;
}

int line_text_y(const RuleLine& l) noexcept {
    return l.sub ? kRuleSubGap : kRuleRowGap;
}

int rules_shown(const std::vector<RuleLine>& lines, int top, int area) noexcept {
    const auto count = static_cast<int>(lines.size());
    int used = 0;
    int shown = 0;
    for (int i = std::max(0, top); i < count; ++i) {
        used += line_height(lines[static_cast<std::size_t>(i)]);
        if (used > area) {
            break;
        }
        ++shown;
    }
    return shown;
}

void rules_keep_visible(RulesPage& p, const std::vector<RuleLine>& lines, int area) noexcept {
    const auto count = static_cast<int>(lines.size());
    // The furthest it scrolls: the last line at the bottom.
    int last_top = 0;
    while (last_top < count && last_top + rules_shown(lines, last_top, area) < count) {
        ++last_top;
    }
    if (p.lit < p.top) {
        p.top = p.lit;
    }
    while (p.top < p.lit && p.lit >= p.top + rules_shown(lines, p.top, area)) {
        ++p.top;
    }
    p.top = std::clamp(p.top, 0, last_top);
}

} // namespace wof
