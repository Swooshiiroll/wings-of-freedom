#include "game/rules_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

using namespace ui;

constexpr SDL_Color kShade{0, 0, 0, 130};
// The slot's panel hides the plane screen under it, so nothing reads through.
constexpr SDL_Color kPanelFill{18, 24, 32, 255};
constexpr SDL_Color kRowLit{70, 82, 104, 255};

// The list, made large (owner, 2026-12-14): most of the screen's width, and down to the hint.
constexpr float kListW = 400.0f;
constexpr float kListY = 44.0f;
constexpr float kSubIndent = 2.0f * kGlyph; // a sub-row's label, two characters in
constexpr float kPanelMargin = 28.0f;       // the slot's panel, each side of the list
constexpr std::size_t kHintLines = 2;       // the longest hint takes two

float fw(int v) {
    return static_cast<float>(v);
}

std::string keys_line(const RulesContext& ctx, const RuleLine* lit) {
    if (ctx.read_only) {
        return "UP/DOWN: READ   ESC: BACK";
    }
    if (lit != nullptr && lit->fixed) { // an Allied pilot's GERMANY: nothing to change
        return "UP/DOWN: RULE   ESC: BACK";
    }
    if (lit != nullptr && lit->kind == RuleKind::Tick) {
        return "UP/DOWN: RULE   ENTER: TICK   ESC: BACK";
    }
    if (lit != nullptr && lit->kind == RuleKind::Button) {
        return "UP/DOWN: RULE   ENTER: CHOOSE   ESC: BACK";
    }
    return "UP/DOWN: RULE   LEFT/RIGHT: CHANGE   ESC: BACK";
}

} // namespace

void draw_rules_page(SDL_Renderer* r, const RulesContext& ctx, const GameRules& rules,
                     const RulesPage& page, const std::string& host, int view_w, int view_h) {
    const float w = fw(view_w);
    const float h = fw(view_h);
    const float x = std::floor((w - kListW) * 0.5f);
    // The list's height: with Navigation Tips off, the key line's room too (owner, 2026-12-14).
    const float area = fw(rules_area(tips()));
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (ctx.multiplayer) { // the lobby's: a full screen, as the other multiplayer screens
        colour(r, kBackground);
        SDL_RenderClear(r);
    } else { // the slot's: over the campaign plane screen, as Training's Rules is
        fill(r, {0.0f, 0.0f, w, h}, kShade);
        // To the bottom, over the plane screen's own key line; this page's is in it.
        const SDL_FRect panel{x - kPanelMargin, 4.0f, kListW + 2.0f * kPanelMargin, h - 8.0f};
        fill(r, panel, kPanelFill);
        frame(r, panel, kDim);
    }
    centred(r, 0.0f, w, 14.0f, "GAME RULES", kTitle, 2.0f);
    // A line under the title for a player reading the host's, and for the slot's; none on the
    // host's own (owner, 2026-12-14).
    const std::string under = !ctx.multiplayer ? "THIS SAVE SLOT'S RULES"
                              : ctx.read_only  ? "SET BY " + host + " - READ ONLY"
                                               : "";
    if (!under.empty()) {
        centred(r, 0.0f, w, 33.0f, under, kDim);
    }
    if (ctx.multiplayer) { // the list's panel, clear of the line under the title
        fill(r, {x - 4.0f, kListY - 2.0f, kListW + 8.0f, area + 4.0f}, kPanel);
    }

    const std::vector<RuleLine> lines = rules_lines(ctx, rules);
    const auto count = static_cast<int>(lines.size());
    const int shown = rules_shown(lines, page.top, rules_area(tips()));
    const RuleLine* lit_line = nullptr;
    float first_text = kListY; // where the first line shown has its text
    float row_y = kListY;
    for (int i = 0; i < shown; ++i) {
        const int at = page.top + i;
        if (at < 0 || at >= count) {
            break;
        }
        const RuleLine& l = lines[static_cast<std::size_t>(at)];
        // Each line's text sits below its gap: an option's wide, a sub-row's narrow, so it hangs
        // close under its row (owner, 2026-12-14).
        const float y = row_y;
        const float ty = y + fw(line_text_y(l));
        row_y += fw(line_height(l));
        if (i == 0) {
            first_text = ty;
        }
        const bool lit = at == page.lit && line_choosable(l);
        if (lit) {
            lit_line = &l;
            fill(r, {x, ty - 2.0f, kListW, 12.0f}, kRowLit);
        }
        switch (l.kind) {
        case RuleKind::Space: // between two sections
            break;
        case RuleKind::Heading: // a section: its name, underlined
            text(r, x + 2.0f, ty, l.label, kTitle);
            fill(r, {x + 2.0f, ty + 9.0f, kListW - 4.0f, 1.0f}, kOff);
            break;
        case RuleKind::Group: // ENEMY NATION(S), over its ticks
            text(r, x + 6.0f, ty, l.label, kText);
            break;
        case RuleKind::Row:
        case RuleKind::Tick: {
            // Greyed: doesn't apply, never lit, never red (owner).
            const SDL_Color label = l.greyed ? kOff : lit ? kTitle : kText;
            text(r, x + 6.0f + (l.sub ? kSubIndent : 0.0f), ty, l.label, label);
            std::string value =
                l.kind == RuleKind::Tick ? (l.value.empty() ? "[ ]" : "[X]") : l.value;
            const bool steps = l.kind == RuleKind::Row && !ctx.read_only && !l.fixed && !l.greyed;
            if (steps) {
                value = "< " + value + " >";
            }
            const SDL_Color c = l.greyed  ? kOff
                                : l.red   ? kBad // Red-Settings: easier than the defaults
                                : l.fixed ? kDim
                                : lit     ? kTitle
                                          : kText;
            text_right(r, x + kListW - 6.0f, ty, value, c);
            break;
        }
        case RuleKind::Button:
            centred(r, x, kListW, ty, l.label, lit ? kTitle : kText);
            break;
        }
    }
    // More above or below: a small arrow at the list's edge, as the slot list has.
    if (page.top > 0) {
        text(r, x + kListW + 4.0f, first_text, "^", kDim);
    }
    if (page.top + shown < count) { // at the list's foot, under whatever the last line is
        text(r, x + kListW + 4.0f, kListY + area - 8.0f, "v", kDim);
    }

    // What the lit rule's choice does.
    if (lit_line != nullptr) {
        float y = kListY + area + 8.0f;
        // Across the screen in the lobby's; within the panel in the slot's.
        const std::size_t chars =
            ctx.multiplayer
                ? 54
                : static_cast<std::size_t>((kListW + 2.0f * kPanelMargin - 16.0f) / kGlyph);
        const std::vector<std::string> said = wrap(rule_hint(ctx, lit_line->id, rules), chars);
        for (std::size_t i = 0; i < said.size() && i < kHintLines; ++i) {
            centred(r, 0.0f, w, y, said[i], kDim);
            y += 10.0f;
        }
    }
    centred(r, 0.0f, w, h - 14.0f, tip(keys_line(ctx, lit_line)), kDim);
}

void draw_rules_sample(SDL_Renderer* r, bool allied_pilot, int view_w, int view_h) {
    RulesContext ctx;
    ctx.multiplayer = false;
    ctx.allied_pilot = allied_pilot;
    GameRules rules = default_rules(ctx);
    // Half the enemies, and an older slot's collisions come in as Enemies Only: both red.
    rules.waves = WaveScaling::Half;
    rules.collisions = Collisions::EnemiesOnly;
    const std::vector<RuleLine> lines = rules_lines(ctx, rules);
    RulesPage page;
    page.lit = std::max(0, line_of(lines, RuleId::Collisions));
    rules_keep_visible(page, lines, rules_area(tips()));
    draw_rules_page(r, ctx, rules, page, "", view_w, view_h);
}

} // namespace wof::game
