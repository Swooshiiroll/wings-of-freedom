#include "core/rules_page.hpp"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <span>
#include <utility>

namespace wof {
namespace {

constexpr float kGlyphW = 8.0f; // the font's character (game/ui_draw.hpp, kGlyph)

// An enum's choices round its ends, `dir` (-1 or 1) from `v`.
template <typename E> [[nodiscard]] E cycled(E v, int count, int dir) noexcept {
    return static_cast<E>(((static_cast<int>(v) + dir) % count + count) % count);
}

// A timed row's next choice round its ends; off its choices, the nearest one past it.
[[nodiscard]] int stepped(int v, std::span<const int> choices, int dir) noexcept {
    const auto n = static_cast<int>(choices.size());
    int at = -1;
    for (int i = 0; i < n; ++i) {
        at = choices[static_cast<std::size_t>(i)] == v ? i : at;
    }
    if (at < 0) {
        at = dir > 0 ? -1 : n;
        for (int i = 0; i < n; ++i) {
            if (choices[static_cast<std::size_t>(i)] < v) {
                at = dir > 0 ? i : i + 1;
            }
        }
    }
    return choices[static_cast<std::size_t>(((at + dir) % n + n) % n)];
}

[[nodiscard]] std::uint8_t tick_bit(RuleId id) noexcept {
    switch (id) {
    case RuleId::EnemyUS:
        return kEnemyUS;
    case RuleId::EnemyGermany:
        return kEnemyGermany;
    case RuleId::EnemyUK:
        return kEnemyUK;
    case RuleId::EnemyJapan:
        return kEnemyJapan;
    default:
        return 0;
    }
}

// The next line that can be lit from `from`, `dir` (-1 or 1) along; round the ends when `round`,
// else stopping at the last. `from` itself when there's none.
[[nodiscard]] int next_lit(const std::vector<RuleLine>& lines, int from, int dir,
                           bool round) noexcept {
    const auto n = static_cast<int>(lines.size());
    int at = from;
    for (int tries = 0; tries < n; ++tries) {
        int next = at + dir;
        if (next < 0 || next >= n) {
            if (!round) {
                return from;
            }
            next = (next + n) % n;
        }
        at = next;
        if (line_choosable(lines[static_cast<std::size_t>(at)])) {
            return at;
        }
    }
    return from;
}

// After the rows changed round it, the lit line back on rule `id` (or the nearest line that can be
// lit), and shown.
void relight(RulesPage& p, const RulesContext& ctx, const GameRules& r, RuleId id, int area) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    const int at = line_of(lines, id);
    if (at >= 0 && line_choosable(lines[static_cast<std::size_t>(at)])) {
        p.lit = at;
    } else {
        p.lit = std::clamp(p.lit, 0, static_cast<int>(lines.size()) - 1);
        if (!line_choosable(lines[static_cast<std::size_t>(p.lit)])) {
            p.lit = next_lit(lines, p.lit, -1, true);
        }
    }
    rules_keep_visible(p, lines, area);
}

// Enter (or a click, `dir`) on the lit line.
RulesDo press(RulesPage& p, const RulesContext& ctx, GameRules& r, int dir, int area) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    if (p.lit < 0 || p.lit >= static_cast<int>(lines.size())) {
        return RulesDo::None;
    }
    const RuleLine& l = lines[static_cast<std::size_t>(p.lit)];
    if (!line_choosable(l)) {
        return RulesDo::None;
    }
    if (l.kind == RuleKind::Button) {
        if (l.id == RuleId::Back) {
            return RulesDo::Back;
        }
        if (ctx.read_only) {
            return RulesDo::None;
        }
        const GameRules was = r;
        r = default_rules(ctx); // RESET TO DEFAULTS
        relight(p, ctx, r, RuleId::Reset, area);
        return r == was ? RulesDo::None : RulesDo::Changed;
    }
    const RuleId id = l.id;
    if (!rule_changeable(ctx, id)) {
        return RulesDo::None;
    }
    if (!rules_step(ctx, r, id, dir)) {
        return RulesDo::None;
    }
    relight(p, ctx, r, id, area);
    return RulesDo::Changed;
}

// --- Saved words ---

template <typename E, std::size_t N> struct Words {
    std::array<std::string_view, N> words;
    [[nodiscard]] std::string_view of(E v) const noexcept {
        const auto i = static_cast<std::size_t>(v);
        return i < N ? words[i] : std::string_view{"?"};
    }
    [[nodiscard]] bool read(std::string_view w, E& out) const noexcept {
        for (std::size_t i = 0; i < N; ++i) {
            if (words[i] == w) {
                out = static_cast<E>(i);
                return true;
            }
        }
        return false;
    }
};

constexpr Words<FightStyle, 4> kStyleWords{{{"turn-fight", "climb-dive", "hit-run", "mixed"}}};
constexpr Words<WaveScaling, 4> kWaveWords{{{"1:4", "1:2", "1:1", "2:1"}}};
constexpr Words<FriendlyFire, 4> kFriendlyWords{{{"none", "collisions", "weapons", "all"}}};
constexpr Words<Penalty, 3> kPenaltyWords{{{"1:1", "+1:-1", "none"}}};
constexpr Words<EnemyAim, 2> kEnemyAimWords{{{"loose", "tight"}}};
constexpr Words<PlayerAim, 4> kPlayerAimWords{{{"none", "loose", "tight", "user"}}};
constexpr Words<Collisions, 3> kCollisionWords{{{"off", "enemies", "on"}}};
constexpr Words<LifeRule, 4> kLifeWords{{{"permadeath", "wave-clear", "time-delay", "instant"}}};
constexpr Words<RunwayUsage, 3> kRunwayWords{{{"once", "cooldown", "open"}}};
constexpr Words<SosRule, 5> kSosWords{
    {{"disabled", "once-per-game", "once-per-player", "every-wave", "unlimited"}}};
constexpr Words<SosVoting, 2> kVotingWords{{{"open", "democratic"}}};
constexpr Words<PointsRule, 3> kPointsWords{{{"individual", "split", "shared"}}};
constexpr Words<BanksRule, 2> kBanksWords{{{"individual", "shared"}}};
constexpr Words<MultiplierRule, 3> kMultiplierWords{{{"timed", "per-wave", "persistent"}}};

struct Timed {
    std::string_view key;
    int GameRules::* field;
    std::span<const int> choices;
};
constexpr std::array<Timed, 7> kTimed{{
    {"delay_s", &GameRules::delay_s, kDelayChoices},
    {"runway_time_s", &GameRules::runway_time_s, kRunwayTimeChoices},
    {"return_window_s", &GameRules::return_window_s, kReturnWindowChoices},
    {"cooldown_s", &GameRules::cooldown_s, kCooldownChoices},
    {"vote_s", &GameRules::vote_s, kVoteChoices},
    {"sos_window_s", &GameRules::sos_window_s, kSosWindowChoices},
    {"mult_timer_s", &GameRules::mult_timer_s, kMultTimerChoices},
}};

} // namespace

float rules_list_x(int view_w) noexcept {
    return std::floor((static_cast<float>(view_w) - kRulesListW) * 0.5f);
}

RulesPage rules_open(const RulesContext& ctx, const GameRules& r) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    RulesPage p;
    p.lit = lines.empty() ? 0 : next_lit(lines, -1, 1, false);
    if (p.lit < 0) {
        p.lit = 0;
    }
    if (runway_changeable(ctx)) { // the first it can change, with the ones under it in view
        p.lit = std::max(p.lit, line_of(lines, RuleId::Cooldown));
        rules_keep_visible(p, lines, kRulesArea);
        p.lit = std::max(0, line_of(lines, RuleId::Runway));
    }
    return p;
}

bool rules_step(const RulesContext& ctx, GameRules& r, RuleId id, int dir) {
    const GameRules was = r;
    switch (id) {
    case RuleId::EnemyUS:
    case RuleId::EnemyGermany:
    case RuleId::EnemyUK:
    case RuleId::EnemyJapan: {
        const std::uint8_t mask = page_nations(ctx);
        const std::uint8_t bit = tick_bit(id);
        if ((mask & bit) == 0) {
            return false; // not on this page
        }
        // What the page shows ticked, and the other side's ticks kept as they are.
        const auto shown = static_cast<std::uint8_t>(r.enemy_nations | page_ticks(ctx, r));
        const auto toggled = static_cast<std::uint8_t>(shown ^ bit);
        if ((toggled & mask) == 0) {
            return false; // the last one ticked stays (owner)
        }
        r.enemy_nations = toggled;
        break;
    }
    case RuleId::Style:
        r.style = cycled(r.style, 4, dir);
        break;
    case RuleId::Waves:
        r.waves = cycled(r.waves, 4, dir);
        break;
    case RuleId::FriendlyFire:
        r.friendly_fire = cycled(r.friendly_fire, 4, dir);
        break;
    case RuleId::Penalty:
        r.penalty = cycled(r.penalty, 3, dir);
        break;
    case RuleId::EnemyAim:
        r.enemy_aim = cycled(r.enemy_aim, 2, dir);
        break;
    case RuleId::PlayerAim:
        r.player_aim = cycled(r.player_aim, 4, dir);
        break;
    case RuleId::Collisions:
        r.collisions = cycled(r.collisions, 3, dir);
        break;
    case RuleId::Life:
        r.life = cycled(r.life, 4, dir);
        break;
    case RuleId::Delay:
        r.delay_s = stepped(r.delay_s, kDelayChoices, dir);
        break;
    case RuleId::RunwayTime:
        r.runway_time_s = stepped(r.runway_time_s, kRunwayTimeChoices, dir);
        break;
    case RuleId::Runway:
        r.runway = cycled(r.runway, 3, dir);
        break;
    case RuleId::ReturnWindow:
        r.return_window_s = stepped(r.return_window_s, kReturnWindowChoices, dir);
        break;
    case RuleId::Cooldown:
        r.cooldown_s = stepped(r.cooldown_s, kCooldownChoices, dir);
        break;
    case RuleId::Sos:
        r.sos = cycled(r.sos, 5, dir);
        if (!ctx.multiplayer && r.sos == SosRule::OncePerPlayer) {
            r.sos = cycled(r.sos, 5, dir); // one pilot: not offered
        }
        break;
    case RuleId::Voting:
        r.voting = cycled(r.voting, 2, dir);
        break;
    case RuleId::VoteTimer:
        r.vote_s = stepped(r.vote_s, kVoteChoices, dir);
        break;
    case RuleId::SosWindow:
        r.sos_window_s = stepped(r.sos_window_s, kSosWindowChoices, dir);
        break;
    case RuleId::Points:
        r.points = cycled(r.points, 3, dir);
        break;
    case RuleId::Banks:
        r.banks = cycled(r.banks, 2, dir);
        break;
    case RuleId::Multiplier:
        r.multiplier = cycled(r.multiplier, 3, dir);
        break;
    case RuleId::MultTimer:
        r.mult_timer_s = stepped(r.mult_timer_s, kMultTimerChoices, dir);
        break;
    case RuleId::Gameplay:
    case RuleId::Spawning:
    case RuleId::Scoring:
    case RuleId::EnemyNations:
    case RuleId::Reset:
    case RuleId::Back:
        return false;
    }
    return !(r == was);
}

RulesDo rules_input(RulesPage& p, const RulesContext& ctx, GameRules& r, MenuInput in, int area) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    if (lines.empty()) {
        return in == MenuInput::Back ? RulesDo::Back : RulesDo::None;
    }
    switch (in) {
    case MenuInput::Up:
    case MenuInput::Down:
        p.lit = next_lit(lines, std::clamp(p.lit, 0, static_cast<int>(lines.size()) - 1),
                         in == MenuInput::Up ? -1 : 1, true);
        rules_keep_visible(p, lines, area);
        return RulesDo::None;
    case MenuInput::Left:
    case MenuInput::Right: {
        if (p.lit < 0 || p.lit >= static_cast<int>(lines.size())) {
            return RulesDo::None;
        }
        const RuleLine& l = lines[static_cast<std::size_t>(p.lit)];
        if (l.kind == RuleKind::Tick) {
            return press(p, ctx, r, 1, area); // Enter or Left/Right ticks it (owner)
        }
        if (l.kind != RuleKind::Row) { // a button presses with Enter only
            return RulesDo::None;
        }
        return press(p, ctx, r, in == MenuInput::Left ? -1 : 1, area);
    }
    case MenuInput::Select:
        return press(p, ctx, r, 1, area);
    case MenuInput::Back:
        return RulesDo::Back;
    case MenuInput::Clear:
        return RulesDo::None;
    }
    return RulesDo::None;
}

int rules_hit(const RulesPage& p, const std::vector<RuleLine>& lines, int view_w, int area,
              float px, float py) noexcept {
    const float x = rules_list_x(view_w);
    if (px < x || px >= x + kRulesListW) {
        return -1;
    }
    const int shown = rules_shown(lines, p.top, area);
    float y = kRulesListY;
    for (int i = 0; i < shown; ++i) {
        const int at = p.top + i;
        if (at < 0 || at >= static_cast<int>(lines.size())) {
            break;
        }
        const RuleLine& l = lines[static_cast<std::size_t>(at)];
        // The line's lit bar starts 2 px over its text (game/rules_view.cpp): its band, the line's
        // height from there.
        const float h = static_cast<float>(line_height(l));
        const float top = y + static_cast<float>(line_text_y(l)) - 2.0f;
        if (py >= top && py < top + h) {
            return line_choosable(l) ? at : -1;
        }
        y += h;
    }
    return -1;
}

void rules_hover(RulesPage& p, const std::vector<RuleLine>& lines, int line) noexcept {
    if (line >= 0 && line < static_cast<int>(lines.size()) &&
        line_choosable(lines[static_cast<std::size_t>(line)])) {
        p.lit = line;
    }
}

RulesDo rules_click(RulesPage& p, const RulesContext& ctx, GameRules& r, int line, float px,
                    int view_w, int area) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    if (line < 0 || line >= static_cast<int>(lines.size()) ||
        !line_choosable(lines[static_cast<std::size_t>(line)])) {
        return RulesDo::None;
    }
    p.lit = line;
    const RuleLine& l = lines[static_cast<std::size_t>(line)];
    int dir = 1;
    if (l.kind == RuleKind::Row) {
        // "< value >" at the list's right, 6 px in (game/rules_view.cpp): back on and around its
        // "<", as the Options rows (arrow_dir); on anywhere else, the label too.
        const float right = rules_list_x(view_w) + kRulesListW - 6.0f;
        const float left = right - static_cast<float>(l.value.size() + 4) * kGlyphW;
        dir = px >= left - kGlyphW && px < left + 2.0f * kGlyphW ? -1 : 1;
    }
    return press(p, ctx, r, dir, area);
}

void rules_wheel(RulesPage& p, const RulesContext& ctx, const GameRules& r, int notches, int area) {
    const std::vector<RuleLine> lines = rules_lines(ctx, r);
    if (lines.empty()) {
        return;
    }
    // The list scrolls under the pointer; the lit line stays (owner, 2026-12-15).
    const auto count = static_cast<int>(lines.size());
    int last_top = 0;
    while (last_top < count && last_top + rules_shown(lines, last_top, area) < count) {
        ++last_top;
    }
    p.top = std::clamp(p.top + notches, 0, last_top);
}

std::string rules_to_text(const GameRules& r, std::string_view prefix) {
    std::string out;
    const auto line = [&](std::string_view key, std::string_view value) {
        out.append(prefix).append(key).append(" = ").append(value).push_back('\n');
    };
    std::string nations;
    for (const auto& [bit, word] : {std::pair{kEnemyUS, "us"}, std::pair{kEnemyGermany, "de"},
                                    std::pair{kEnemyUK, "uk"}, std::pair{kEnemyJapan, "jp"}}) {
        if ((r.enemy_nations & bit) != 0) {
            nations += (nations.empty() ? "" : " ") + std::string(word);
        }
    }
    line("enemy_nations", nations);
    line("style", kStyleWords.of(r.style));
    line("waves", kWaveWords.of(r.waves));
    line("friendly_fire", kFriendlyWords.of(r.friendly_fire));
    line("penalty", kPenaltyWords.of(r.penalty));
    line("enemy_aim", kEnemyAimWords.of(r.enemy_aim));
    line("player_aim", kPlayerAimWords.of(r.player_aim));
    line("collisions", kCollisionWords.of(r.collisions));
    line("life", kLifeWords.of(r.life));
    line("runway", kRunwayWords.of(r.runway));
    line("sos", kSosWords.of(r.sos));
    line("voting", kVotingWords.of(r.voting));
    line("points", kPointsWords.of(r.points));
    line("banks", kBanksWords.of(r.banks));
    line("multiplier", kMultiplierWords.of(r.multiplier));
    for (const Timed& t : kTimed) {
        line(t.key, std::to_string(r.*t.field));
    }
    return out;
}

bool rule_from_text(std::string_view key, std::string_view value, GameRules& r) {
    if (key == "enemy_nations") {
        std::uint8_t bits = 0;
        std::string_view left = value;
        while (!left.empty()) {
            const auto sp = left.find(' ');
            const std::string_view word = left.substr(0, sp);
            left = sp == std::string_view::npos ? std::string_view{} : left.substr(sp + 1);
            if (word.empty()) {
                continue;
            }
            if (word == "us") {
                bits |= kEnemyUS;
            } else if (word == "de") {
                bits |= kEnemyGermany;
            } else if (word == "uk") {
                bits |= kEnemyUK;
            } else if (word == "jp") {
                bits |= kEnemyJapan;
            } else {
                return false;
            }
        }
        if (bits == 0) {
            return false; // one always stays ticked
        }
        r.enemy_nations = bits;
        return true;
    }
    if (key == "style") {
        return kStyleWords.read(value, r.style);
    }
    if (key == "waves") {
        return kWaveWords.read(value, r.waves);
    }
    if (key == "friendly_fire") {
        return kFriendlyWords.read(value, r.friendly_fire);
    }
    if (key == "penalty") {
        return kPenaltyWords.read(value, r.penalty);
    }
    if (key == "enemy_aim") {
        return kEnemyAimWords.read(value, r.enemy_aim);
    }
    if (key == "player_aim") {
        return kPlayerAimWords.read(value, r.player_aim);
    }
    if (key == "collisions") {
        return kCollisionWords.read(value, r.collisions);
    }
    if (key == "life") {
        return kLifeWords.read(value, r.life);
    }
    if (key == "runway") {
        return kRunwayWords.read(value, r.runway);
    }
    if (key == "sos") {
        return kSosWords.read(value, r.sos);
    }
    if (key == "voting") {
        return kVotingWords.read(value, r.voting);
    }
    if (key == "points") {
        return kPointsWords.read(value, r.points);
    }
    if (key == "banks") {
        return kBanksWords.read(value, r.banks);
    }
    if (key == "multiplier") {
        return kMultiplierWords.read(value, r.multiplier);
    }
    for (const Timed& t : kTimed) {
        if (key == t.key) {
            int v = 0;
            const auto [end, err] = std::from_chars(value.data(), value.data() + value.size(), v);
            if (err != std::errc{} || end != value.data() + value.size() ||
                std::find(t.choices.begin(), t.choices.end(), v) == t.choices.end()) {
                return false;
            }
            r.*t.field = v;
            return true;
        }
    }
    return false;
}

Nation pick_run_enemy(Nation home, const GameRules& r, Rng& rng) noexcept {
    const Foes foes = foes_of(home);
    std::array<Nation, kRosterNations.size()> ticked{};
    int count = 0;
    for (int i = 0; i < foes.count; ++i) {
        const Nation n = foes.nations[static_cast<std::size_t>(i)];
        if ((r.enemy_nations & enemy_bit(n)) != 0) {
            ticked[static_cast<std::size_t>(count++)] = n;
        }
    }
    if (count == 0 || count == foes.count) {
        return pick_enemy(home, rng); // every foe: today's draw
    }
    const std::uint32_t i = count > 1 ? rng.next_below(static_cast<std::uint32_t>(count)) : 0u;
    return ticked[static_cast<std::size_t>(i)];
}

GameRules slot_rules_from(const SlotStamp& stamp, HeightRule enemy_aim, bool collisions) noexcept {
    GameRules r = stamp.rules;
    if (!stamp.has_rules) { // from before the rules: Options' old two, once
        r.enemy_aim = enemy_aim_of(enemy_aim);
        r.collisions = collisions_of(collisions);
    }
    return r;
}

bool slot_rules_locked(const SlotStamp& stamp) noexcept {
    return !stamp.has_rules || stamp.rules_locked;
}

GameRules run_rules(const GameRules& slot, bool inside_save, bool training) noexcept {
    const GameRules defaults = default_rules(RulesContext{false, false, false, false, false});
    const GameRules& mine = inside_save ? slot : defaults;
    if (!training) {
        return mine;
    }
    GameRules r = defaults;
    r.enemy_aim = mine.enemy_aim;
    r.collisions = mine.collisions;
    return r;
}

} // namespace wof
