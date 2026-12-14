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

constexpr float kListW = 340.0f; // wide enough for ENEMY FIGHTING STYLE < CLIMB & DIVE >
constexpr float kListY = 48.0f;
constexpr float kRowH = 14.0f;              // a small gap between the rows (owner, 2026-12-14)
constexpr float kTextY = 3.0f;              // the text, centred in its row
constexpr float kSubIndent = 2.0f * kGlyph; // a sub-row's label, two characters in
constexpr float kPanelMargin = 28.0f;       // the slot's panel, each side of the list
constexpr std::size_t kHintLines = 3;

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
    const std::string under = !ctx.multiplayer ? "THIS SAVE SLOT'S RULES"
                              : ctx.read_only  ? "SET BY " + host + " - READ ONLY"
                                               : "A CHANGE CLEARS EVERYONE'S READY";
    centred(r, 0.0f, w, 34.0f, under, kDim);
    if (ctx.multiplayer) {
        fill(r, {x - 4.0f, kListY - 4.0f, kListW + 8.0f, fw(kRulesShown) * kRowH + 6.0f}, kPanel);
    }

    const std::vector<RuleLine> lines = rules_lines(ctx, rules);
    const auto count = static_cast<int>(lines.size());
    const RuleLine* lit_line = nullptr;
    for (int i = 0; i < kRulesShown; ++i) {
        const int at = page.top + i;
        if (at < 0 || at >= count) {
            break;
        }
        const RuleLine& l = lines[static_cast<std::size_t>(at)];
        const float y = kListY + fw(i) * kRowH;
        const bool lit = at == page.lit && line_choosable(l);
        if (lit) {
            lit_line = &l;
            fill(r, {x, y + 1.0f, kListW, kRowH - 2.0f}, kRowLit);
        }
        switch (l.kind) {
        case RuleKind::Space: // between two sections
            break;
        case RuleKind::Heading: // a section: its name, underlined
            text(r, x + 2.0f, y + kTextY, l.label, kTitle);
            fill(r, {x + 2.0f, y + 12.0f, kListW - 4.0f, 1.0f}, kOff);
            break;
        case RuleKind::Group: // ENEMY NATION(S), over its ticks
            text(r, x + 6.0f, y + kTextY, l.label, kText);
            break;
        case RuleKind::Row:
        case RuleKind::Tick: {
            // Greyed: doesn't apply, never lit, never red (owner).
            const SDL_Color label = l.greyed ? kOff : lit ? kTitle : kText;
            text(r, x + 6.0f + (l.sub ? kSubIndent : 0.0f), y + kTextY, l.label, label);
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
            text_right(r, x + kListW - 6.0f, y + kTextY, value, c);
            break;
        }
        case RuleKind::Button:
            centred(r, x, kListW, y + kTextY, l.label, lit ? kTitle : kText);
            break;
        }
    }
    // More above or below: a small arrow at the list's edge, as the slot list has.
    if (page.top > 0) {
        text(r, x + kListW + 4.0f, kListY + kTextY, "^", kDim);
    }
    if (page.top + kRulesShown < count) {
        text(r, x + kListW + 4.0f, kListY + fw(kRulesShown - 1) * kRowH + kTextY, "v", kDim);
    }

    // What the lit rule's choice does.
    if (lit_line != nullptr) {
        float y = kListY + fw(kRulesShown) * kRowH + 8.0f;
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
    rules_keep_visible(page, static_cast<int>(lines.size()), kRulesShown);
    draw_rules_page(r, ctx, rules, page, "", view_w, view_h);
}

} // namespace wof::game
