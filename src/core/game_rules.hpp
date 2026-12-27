#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/planes.hpp"
#include "core/weapons.hpp"

namespace wof {

// The game rules (design/bots_and_rules.md, #361): the host's in multiplayer, each save slot's in
// singleplayer. Their defaults are today's game. Step 1 of #361 draws them on the mock-ups; step 2
// wires them into the battle.

// The nations the enemy can be: a bit for each playable one. At least one is always ticked.
inline constexpr std::uint8_t kEnemyUS = 1u;
inline constexpr std::uint8_t kEnemyGermany = 2u;
inline constexpr std::uint8_t kEnemyUK = 4u;
inline constexpr std::uint8_t kEnemyJapan = 8u;
inline constexpr std::uint8_t kEnemyAll = kEnemyUS | kEnemyGermany | kEnemyUK | kEnemyJapan;

enum class FightStyle : std::uint8_t { TurnFight, ClimbDive, HitRun, Mixed };
enum class WaveScaling : std::uint8_t { Quarter, Half, Standard, Double }; // 1:4 1:2 1:1 2:1
enum class FriendlyFire : std::uint8_t { None, CollisionsOnly, WeaponsOnly, All };
enum class Penalty : std::uint8_t { OneOne, PlusMinus, None }; // 1:1, +1:-1, None
enum class EnemyAim : std::uint8_t { Loose, Tight };
enum class PlayerAim : std::uint8_t { None, Loose, Tight, User };
enum class Collisions : std::uint8_t { Off, EnemiesOnly, On };
enum class LifeRule : std::uint8_t { Permadeath, WaveClear, TimeDelay, Instant };
enum class RunwayUsage : std::uint8_t { Once, Cooldown, Open };
enum class SosRule : std::uint8_t { Disabled, OncePerGame, OncePerPlayer, EveryWave, Unlimited };
enum class SosVoting : std::uint8_t { Open, Democratic };
enum class PointsRule : std::uint8_t { Individual, Split, Shared };
enum class BanksRule : std::uint8_t { Individual, Shared };
enum class MultiplierRule : std::uint8_t { Timed, PerWave, Persistent };

// Every rule, each at its default: multiplayer's (singleplayer's differ only in the nations,
// default_rules).
struct GameRules {
    std::uint8_t enemy_nations = kEnemyGermany;
    FightStyle style = FightStyle::Mixed;
    WaveScaling waves = WaveScaling::Standard;
    FriendlyFire friendly_fire = FriendlyFire::All;
    Penalty penalty = Penalty::None;
    EnemyAim enemy_aim = EnemyAim::Loose;
    PlayerAim player_aim = PlayerAim::User;
    Collisions collisions = Collisions::On;
    LifeRule life = LifeRule::TimeDelay;
    int delay_s = 10;       // 5 to 60, in 5s
    int runway_time_s = 30; // 15, 30, 45, 60
    RunwayUsage runway = RunwayUsage::Cooldown;
    int return_window_s = 30; // 15, 30, 45, 60, 90, 120
    int cooldown_s = 120;     // 30, 45, 60, 90, 120, 150, 180
    SosRule sos = SosRule::EveryWave;
    SosVoting voting = SosVoting::Democratic;
    int vote_s = 15;       // 10, 15, 20, 30
    int sos_window_s = 30; // 15, 30, 45, 60
    PointsRule points = PointsRule::Shared;
    BanksRule banks = BanksRule::Individual;
    MultiplierRule multiplier = MultiplierRule::Timed;
    int mult_timer_s = 20; // 10, 15, 20, 30, 45, 60
    friend bool operator==(const GameRules&, const GameRules&) = default;
};

// Each timed row's choices, in seconds, in the page's order.
inline constexpr std::array<int, 12> kDelayChoices{5, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60};
inline constexpr std::array<int, 4> kRunwayTimeChoices{15, 30, 45, 60};
inline constexpr std::array<int, 6> kReturnWindowChoices{15, 30, 45, 60, 90, 120};
inline constexpr std::array<int, 7> kCooldownChoices{30, 45, 60, 90, 120, 150, 180};
inline constexpr std::array<int, 4> kVoteChoices{10, 15, 20, 30};
inline constexpr std::array<int, 4> kSosWindowChoices{15, 30, 45, 60};
inline constexpr std::array<int, 6> kMultTimerChoices{10, 15, 20, 30, 45, 60};

// Whether every rule is one of its choices: at least one nation ticked, each timed row one of its
// own (a network message's rules are checked with it).
[[nodiscard]] bool rules_valid(const GameRules& r) noexcept;

enum class RuleId : std::uint8_t; // a line of the page (below)

// Whose page it is.
struct RulesContext {
    bool multiplayer = true;
    // Singleplayer: the slot's plane screen is on an Allied nation, which fights the Axis.
    bool allied_pilot = false;
    // A player reading the host's rules, or rules fixed since (a slot's after its first campaign
    // run, a co-op save's after its first battle; owner): shown, never changed, but for the
    // runway's rows on a page of your own (runway_changeable).
    bool read_only = false;
    // Changeable now, but fixed once flown (owner, 2026-12-15): the page warns, in yellow.
    bool fixed_later = false;
    // The host's page of their co-op save once its first battle has fixed the rules: BACK's hint
    // says they're locked, not that the host sets them (owner, 2026-12-15).
    bool host_locked = false;
};

// Whose page still changes the runway's rows once its rules are fixed: a flown slot's, and the
// host's of a co-op save that has flown. (A player only reads the host's.)
[[nodiscard]] bool runway_changeable(const RulesContext& ctx) noexcept;
// Whether the page can change rule `id`: any while the rules aren't fixed, then only how often and
// how long the runway shuts (Runway Usage, Return Window, Runway Cooldown).
[[nodiscard]] bool rule_changeable(const RulesContext& ctx, RuleId id) noexcept;
// A flown save's rules after a change on its page: `kept` with only the runway's from `page`, so
// nothing else of a save's, its Banks above all, can move once points are banked under it.
[[nodiscard]] GameRules with_runway(const GameRules& kept, const GameRules& page) noexcept;

// The nations a page offers a tick for: every one in the lobby, the other side's in a slot.
[[nodiscard]] std::uint8_t page_nations(const RulesContext& ctx) noexcept;
// The ones shown ticked. A slot from before Japan never ticked an Allied pilot's enemies: with none
// of the other side's ticked they all are, as pick_run_enemy draws.
[[nodiscard]] std::uint8_t page_ticks(const RulesContext& ctx, const GameRules& r) noexcept;

// The defaults: multiplayer's enemy is Germany; a slot's pilots fight every nation of the other
// side (owner, for a German pilot; an Allied one's since Japan, the owner's confirmation pending).
[[nodiscard]] GameRules default_rules(const RulesContext& ctx) noexcept;

// --- In the battle (step 2) ---

// The height rule the enemy's rounds (AI pilots', flak's, the SOS escort's) are judged by: Loose is
// the forgiving band, Tight the strict one.
[[nodiscard]] HeightRule enemy_height_rule(const GameRules& r) noexcept;
// The rule every player's rounds follow when the host sets one (None is auto-aim); nothing under
// User, where each player's own Options choice stands.
[[nodiscard]] std::optional<HeightRule> forced_player_rule(const GameRules& r) noexcept;
// Whether teammates' weapons hit each other, and whether teammates collide (Friendly Fire).
[[nodiscard]] bool teammates_hit(const GameRules& r) noexcept;
[[nodiscard]] bool teammates_collide(const GameRules& r) noexcept;
// The nations ticked, in the order United States, Germany, United Kingdom, Japan; at least one.
[[nodiscard]] std::vector<Nation> ticked_nations(const GameRules& r);
// The tick for a nation (0 for one that can't be the enemy).
[[nodiscard]] std::uint8_t enemy_bit(Nation n) noexcept;
// The wave scaling's factor: ¼, ½, 1 or 2.
[[nodiscard]] float wave_factor(WaveScaling w) noexcept;

// Today's options read as the nearest rules (owner, design/bots_and_rules.md): an enemy aim of
// forgiving or auto is Loose and strict Tight; mid-air collisions on are On and off Enemies Only
// (today's Off stops only your collisions with enemies); friendly fire on is All, off None; the
// teamkill penalty on is 1:1, off None.
[[nodiscard]] EnemyAim enemy_aim_of(HeightRule old) noexcept;
[[nodiscard]] Collisions collisions_of(bool mid_air_on) noexcept;
[[nodiscard]] FriendlyFire friendly_fire_of(bool on) noexcept;
[[nodiscard]] Penalty penalty_of(bool on) noexcept;

// A line of the page.
enum class RuleId : std::uint8_t {
    Gameplay, // the three sections' headings
    Spawning,
    Scoring,
    EnemyNations, // Enemy Nation(s): the heading row over its ticks (owner, 2026-12-14)
    EnemyUS,
    EnemyGermany,
    EnemyUK,
    EnemyJapan,
    Style,
    Waves,
    FriendlyFire,
    Penalty,
    EnemyAim,
    PlayerAim,
    Collisions,
    Life,
    Delay,
    RunwayTime,
    Runway,
    ReturnWindow,
    Cooldown,
    Sos,
    Voting,
    VoteTimer,
    SosWindow,
    Points,
    Banks,
    Multiplier,
    MultTimer,
    Reset,
    Back,
};

enum class RuleKind : std::uint8_t {
    Space,   // a blank line between two sections (owner, 2026-12-14)
    Heading, // a section's: GAMEPLAY
    Group,   // a row that heads others and has no value of its own: ENEMY NATION(S)
    Row,     // a rule, changed with Left and Right
    Tick,    // a nation's tick
    Button,  // RESET TO DEFAULTS, BACK
};

struct RuleLine {
    RuleKind kind = RuleKind::Row;
    RuleId id = RuleId::Back;
    std::string label;
    std::string value;   // a row's choice; a tick's "X" or ""
    bool sub = false;    // indented under the row it belongs to
    bool greyed = false; // doesn't apply now: never lit
};

// The page's lines, in the spec's order. A row that applies only under some of its parent's
// choices is greyed (or, Delay, left out) otherwise; a read-only page ends with BACK alone.
[[nodiscard]] std::vector<RuleLine> rules_lines(const RulesContext& ctx, const GameRules& r);
// Whether a line can be lit: a rule, a tick or a button that isn't greyed.
[[nodiscard]] bool line_choosable(const RuleLine& l) noexcept;
// The line showing `id`, or -1.
[[nodiscard]] int line_of(const std::vector<RuleLine>& lines, RuleId id) noexcept;
// What the page says about the lit line's choice: the owner's hints where the spec gives them.
[[nodiscard]] std::string rule_hint(const RulesContext& ctx, RuleId id, const GameRules& r);
// (Red-Settings, easier choices drawn red and earning no looks, was removed: owner, 2026-12-18,
// #389. Every choice is drawn alike, and the looks and bests are earned under any rules.)

// The lobby's short summary (owner, 2026-12-14): the rules changed from their defaults, fitted to
// `lines` lines of `chars` characters. A value that doesn't fit beside its label, two spaces
// apart, goes on the next line, right-aligned (an empty label). A rule greyed (it doesn't apply)
// isn't listed. DEFAULT RULES when none is changed; the last line says + N MORE when they don't
// all fit.
struct SummaryLine {
    std::string label;
    std::string value;
};
[[nodiscard]] std::vector<SummaryLine> rules_summary(const GameRules& r, std::size_t lines,
                                                     std::size_t chars);

// The page's scroll (it's longer than the screen; owner, 2026-12-14): the lit line and the first
// shown.
struct RulesPage {
    int lit = 0;
    int top = 0;
};
// The lines' spacing in view pixels (owner, 2026-12-14): a gap between options, and a sub-row (a
// tick, Penalty, Delay...) close under the row it belongs to. Each line is its gap above, then
// its 8-high text.
inline constexpr int kRuleRowGap = 6;
inline constexpr int kRuleSubGap = 3;
inline constexpr int kRuleLineH = kRuleRowGap + 8;
inline constexpr int kRuleSubLineH = kRuleSubGap + 8;
[[nodiscard]] int line_height(const RuleLine& l) noexcept;
[[nodiscard]] int line_text_y(const RuleLine& l) noexcept;
// The list's height, the same on the lobby's page and the slot's; with Navigation Tips off it
// takes the key line's room too (owner, 2026-12-14).
inline constexpr int kRulesArea = 180;
inline constexpr int kRulesAreaNoTips = kRulesArea + 14;
[[nodiscard]] constexpr int rules_area(bool tips) noexcept {
    return tips ? kRulesArea : kRulesAreaNoTips;
}
// How many lines from `top` fit in `area` pixels.
[[nodiscard]] int rules_shown(const std::vector<RuleLine>& lines, int top, int area) noexcept;
// Keeps the lit line among those shown from `top`, as the slot list does, never scrolling past
// the end.
void rules_keep_visible(RulesPage& p, const std::vector<RuleLine>& lines, int area) noexcept;

} // namespace wof
