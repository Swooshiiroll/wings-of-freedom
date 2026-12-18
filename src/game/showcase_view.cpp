#include "game/showcase_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "core/fighter.hpp"
#include "core/raster.hpp"
#include "core/text.hpp"
#include "core/unlocks.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f;  // the debug font's character size
constexpr float kRowH = 12.0f;  // a plane's row
constexpr float kLookH = 21.0f; // a look's two lines
constexpr float kNameH = 16.0f; // the plane's name over its views

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kGood{150, 210, 130, 255};

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    ui::text(r, x, y, s, c); // (in capitals, as all text, #381)
}

void centred(SDL_Renderer* r, float cx, float y, const std::string& s, SDL_Color c,
             float size = 1.0f) {
    const float w = static_cast<float>(s.size()) * kGlyph * size;
    float sx = 1.0f;
    float sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * size, sy * size);
    text(r, std::floor((cx - w * 0.5f) / size), std::floor(y / size), s, c);
    SDL_SetRenderScale(r, sx, sy);
}

[[nodiscard]] Nation nation_of(const Showcase& s) {
    return kRosterNations[static_cast<std::size_t>(
        std::clamp(s.nation, 0, static_cast<int>(kRosterNations.size()) - 1))];
}

[[nodiscard]] const NationProgress& progress_of(const Showcase& s, const Progress& g) {
    return g.nations[static_cast<std::size_t>(nation_slot(nation_of(s)))];
}

// The planes you own, by their step in the line: the list's rows.
[[nodiscard]] std::vector<int> owned_steps(const Showcase& s, const Progress& g) {
    std::vector<int> out;
    const NationProgress& n = progress_of(s, g);
    const auto size = fighter_line(n.nation).size();
    for (std::size_t step = 0; step < size; ++step) {
        if (n.planes[step].owned) {
            out.push_back(static_cast<int>(step));
        }
    }
    return out;
}

struct Layout {
    float list_x = 0.0f;
    float list_y = 0.0f;
    float list_w = 0.0f;
    float panel_x = 0.0f;
    float panel_y = 0.0f;
    float panel_w = 0.0f;
    float panel_h = 0.0f;
    float looks_y = 0.0f;
    SDL_FRect back_box{}; // BACK, in the bottom-left corner above the key line (#383)
};

constexpr float kNationY = 30.0f; // the nation row's words
constexpr float kBackW = 72.0f;   // BACK, as wide as the save slots' buttons
constexpr float kBackH = 13.0f;

// The nation row's words, for the lit bar and the mouse.
[[nodiscard]] std::string nation_words(const std::string& nation) {
    return "<  " + nation + "  >";
}

[[nodiscard]] Layout layout_of(int view_w, int view_h) {
    Layout l;
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    l.list_x = std::floor(w * 0.04f);
    l.list_y = 50.0f;
    l.list_w = 120.0f; // the longest name, BEAUFIGHTER IF, and its margin
    l.panel_x = l.list_x + l.list_w + 12.0f;
    l.panel_y = 46.0f;
    l.panel_w = w - l.panel_x - l.list_x;
    // Taller since the looks are two lines each: three still end above the hint line.
    l.panel_h = std::floor((h - 46.0f - 28.0f) * 0.66f);
    l.looks_y = l.panel_y + l.panel_h + 8.0f;
    l.back_box = {l.list_x, h - 32.0f, kBackW, kBackH};
    return l;
}

// The nation row's box, round `words` centred across the view.
[[nodiscard]] SDL_FRect nation_box(int view_w, const std::string& words) {
    const float tw = static_cast<float>(words.size()) * kGlyph;
    return {std::floor((static_cast<float>(view_w) - tw) * 0.5f) - 6.0f, kNationY - 3.0f,
            tw + 12.0f, kGlyph + 5.0f};
}

// A look's two lines, each short enough for the panel: its kind and whether it's on; and its name
// and year. Only looks you have are shown (owner, 2026-12-10).
void look_lines(const PlaneProgress& p, PlaneId plane, Look look, std::string& first,
                std::string& second) {
    const LookInfo info = look_info(plane, look);
    const char* kind = look == Look::Plain  ? "PLAIN"
                       : look == Look::Tour ? "TOUR COMPLETE"
                       : experte(plane)     ? "EXPERTE"
                                            : "ACE";
    first = std::string(kind) + (p.look == look ? " - EQUIPPED" : "");
    second.clear();
    if (look != Look::Plain) {
        second = std::string(info.name);
        if (info.year > 0) {
            second += ", " + std::to_string(info.year);
        }
    }
}

} // namespace

ShowcaseArt::~ShowcaseArt() {
    clear();
}

void ShowcaseArt::clear() noexcept {
    for (auto& [key, v] : made_) {
        for (SDL_Texture* t : {v.side.texture, v.top.texture}) {
            if (t != nullptr) {
                SDL_DestroyTexture(t);
            }
        }
    }
    made_.clear();
}

ShowcaseArt::Profile ShowcaseArt::render(const std::vector<Block>& model, OrthoView view, int px,
                                         float reach) {
    const int size = static_cast<int>(std::ceil(reach * static_cast<float>(px))) * 2 + 8;
    const float mid = static_cast<float>(size) * 0.5f;
    const Sprite s = render_ortho(model, view, size, size, mid, mid, static_cast<float>(px));
    // Cropped to what's drawn.
    int x0 = size;
    int y0 = size;
    int x1 = -1;
    int y1 = -1;
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            if ((s.at(x, y) >> 24u) != 0u) {
                x0 = std::min(x0, x);
                y0 = std::min(y0, y);
                x1 = std::max(x1, x);
                y1 = std::max(y1, y);
            }
        }
    }
    Profile p;
    if (x1 >= x0 && y1 >= y0) {
        p.w = x1 - x0 + 1;
        p.h = y1 - y0 + 1;
        std::vector<std::uint32_t> pixels(static_cast<std::size_t>(p.w) *
                                          static_cast<std::size_t>(p.h));
        for (int y = 0; y < p.h; ++y) {
            for (int x = 0; x < p.w; ++x) {
                pixels[static_cast<std::size_t>(y * p.w + x)] = s.at(x0 + x, y0 + y);
            }
        }
        p.texture = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC,
                                      p.w, p.h);
        if (p.texture != nullptr) {
            SDL_UpdateTexture(p.texture, nullptr, pixels.data(), p.w * 4);
            SDL_SetTextureScaleMode(p.texture, SDL_SCALEMODE_NEAREST);
            SDL_SetTextureBlendMode(p.texture, SDL_BLENDMODE_BLEND);
        }
    }
    return p;
}

ShowcaseArt::Views ShowcaseArt::views(ModelId id, Look look, int max_w, int max_h) {
    const auto key = std::make_tuple(id, look, max_w, max_h);
    const auto found = made_.find(key);
    if (found != made_.end()) {
        return found->second;
    }
    const std::vector<Block> model = plane_model(id, look);
    // The model's reach: across (x), along (y) and up and down (z).
    float reach = 1.0f;
    float lo_x = 0.0f;
    float hi_x = 0.0f;
    float lo_y = 0.0f;
    float hi_y = 0.0f;
    float lo_z = 0.0f;
    float hi_z = 0.0f;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            reach = std::max({reach, std::abs(c.x), std::abs(c.y), std::abs(c.z)});
            lo_x = std::min(lo_x, c.x);
            hi_x = std::max(hi_x, c.x);
            lo_y = std::min(lo_y, c.y);
            hi_y = std::max(hi_y, c.y);
            lo_z = std::min(lo_z, c.z);
            hi_z = std::max(hi_z, c.z);
        }
    }
    // One whole number of pixels to the u for both: crisp pixel art, and the two views match.
    const ShowcaseFit fit = showcase_fit(hi_y - lo_y, hi_x - lo_x, hi_z - lo_z, max_w, max_h);
    Views v;
    v.side = render(model, OrthoView::Side, fit.px, reach);
    v.top = render(model, OrthoView::Top, fit.px, reach);
    v.side_w = fit.side_w;
    made_.emplace(key, v);
    return v;
}

void draw_showcase(SDL_Renderer* r, ShowcaseArt& art, const Showcase& s, const Progress& g,
                   int view_w, int view_h) {
    SDL_SetRenderDrawColor(r, 22, 30, 40, 255);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    const Layout l = layout_of(view_w, view_h);
    centred(r, w * 0.5f, 8.0f, "HANGAR", kTitle, 2.0f);
    // The nation row, lit when the keys are on it (#383).
    const bool on_nation = !s.in_looks && s.row == ShowcaseRow::Nation;
    const bool on_planes = !s.in_looks && s.row == ShowcaseRow::Planes;
    const std::string words = nation_words(capitals(nation_name(nation_of(s))));
    if (on_nation) {
        const SDL_FRect bar = nation_box(view_w, words);
        SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
        SDL_RenderFillRect(r, &bar);
    }
    centred(r, w * 0.5f, kNationY, words, on_nation ? kTitle : s.in_looks ? kDim : kText);

    // The planes you own: the lit one's bar is faint while the keys are elsewhere.
    const std::vector<int> steps = owned_steps(s, g);
    const FighterLine line = fighter_line(nation_of(s));
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const float y = l.list_y + static_cast<float>(i) * kRowH;
        const int step = steps[i];
        const bool lit = step == s.plane;
        if (lit) {
            const SDL_FRect bar{l.list_x, y - 2.0f, l.list_w, kRowH - 1.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 120, on_planes ? 60 : 30);
            SDL_RenderFillRect(r, &bar);
        }
        const PlaneId id = line[static_cast<std::size_t>(step)];
        text(r, l.list_x + 4.0f, y, capitals(model_name(id)), lit ? kTitle : kText);
    }

    // The lit plane in the look shown, from the side and from above, at one scale (owner,
    // 2026-12-11), under its name.
    const PlaneId plane = showcase_plane(s);
    const SDL_FRect panel{l.panel_x, l.panel_y, l.panel_w, l.panel_h};
    SDL_SetRenderDrawColor(r, 46, 58, 70, 255);
    SDL_RenderFillRect(r, &panel);
    text(r, l.panel_x + 4.0f, l.panel_y + 4.0f, capitals(plane_type(plane).name), kText);
    const float views_y = l.panel_y + kNameH;
    const float views_h = l.panel_h - kNameH;
    const ShowcaseArt::Views v = art.views(plane_type(plane).model, showcase_shown(s, g),
                                           static_cast<int>(l.panel_w), static_cast<int>(views_h));
    const auto side_w = static_cast<float>(v.side_w);
    // Each view centred in its share of the panel.
    const auto put = [&](const ShowcaseArt::Profile& p, float x, float w_share) {
        if (p.texture == nullptr) {
            return;
        }
        const SDL_FRect dst{std::floor(x + (w_share - static_cast<float>(p.w)) * 0.5f),
                            std::floor(views_y + (views_h - static_cast<float>(p.h)) * 0.5f),
                            static_cast<float>(p.w), static_cast<float>(p.h)};
        SDL_RenderTexture(r, p.texture, nullptr, &dst);
    };
    put(v.side, l.panel_x, side_w);
    put(v.top, l.panel_x + side_w, l.panel_w - side_w);
    SDL_SetRenderDrawColor(r, 70, 84, 96, 255);
    SDL_RenderLine(r, l.panel_x + side_w, views_y + 2.0f, l.panel_x + side_w,
                   l.panel_y + l.panel_h - 4.0f);

    // Its looks.
    const NationProgress& n = progress_of(s, g);
    const PlaneProgress& pp = n.planes[static_cast<std::size_t>(std::max(0, s.plane))];
    for (int i = 0; i < showcase_looks(s, g); ++i) {
        const Look look = showcase_look_at(s, g, i);
        const float y = l.looks_y + static_cast<float>(i) * kLookH;
        const bool lit = s.in_looks && static_cast<int>(look) == s.look;
        if (lit) {
            const SDL_FRect bar{l.panel_x, y - 2.0f, l.panel_w, kLookH - 2.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
            SDL_RenderFillRect(r, &bar);
        }
        std::string first;
        std::string second;
        look_lines(pp, plane, look, first, second);
        text(r, l.panel_x + 2.0f, y, first, pp.look == look ? kGood : lit ? kTitle : kText);
        text(r, l.panel_x + 2.0f, y + 9.0f, second, kText);
    }

    // BACK, in the bottom-left corner wherever the plane list ends (#383).
    ui::button(r, l.back_box, "BACK", !s.in_looks && s.row == ShowcaseRow::Back, true);

    // Two spaces between the hints, so each line fits the narrowest view (480 px); the longest
    // is 52 characters, 416 px. None with Navigation Tips off (#358). Kept as words: this
    // screen's centred() measures by characters, so it can't centre the pad's buttons that
    // ui::prompt would put in.
    const char* keys = s.in_looks  ? "UP/DOWN: PAINT  LEFT: PLANES  ENTER: EQUIP  ESC: BACK"
                       : on_nation ? "LEFT/RIGHT: NATION  DOWN: PLANES  ESC: BACK"
                       : on_planes ? "UP/DOWN: PLANE  RIGHT: PAINT  Q/E: NATION  ESC: BACK"
                                   : "UP/DOWN: PLANE  ENTER: BACK  ESC: BACK";
    centred(r, w * 0.5f, h - 14.0f, ui::tips() ? std::string(keys) : std::string(), kDim);
}

ShowcaseHit showcase_hit(const Showcase& s, const Progress& g, int view_w, int view_h, float x,
                         float y, int& index) {
    const Layout l = layout_of(view_w, view_h);
    const auto inside = [&](const SDL_FRect& b) {
        return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
    };
    if (inside(l.back_box)) {
        return ShowcaseHit::Back;
    }
    const SDL_FRect nation = nation_box(view_w, nation_words(nation_name(nation_of(s))));
    if (inside(nation)) {
        return x < nation.x + nation.w * 0.5f ? ShowcaseHit::NationPrev : ShowcaseHit::NationNext;
    }
    if (x >= l.list_x && x < l.list_x + l.list_w && y >= l.list_y - 2.0f) {
        const std::vector<int> steps = owned_steps(s, g);
        const auto row = static_cast<std::size_t>((y - (l.list_y - 2.0f)) / kRowH);
        if (row < steps.size()) {
            index = steps[row];
            return ShowcaseHit::Plane;
        }
    }
    if (x >= l.panel_x && x < l.panel_x + l.panel_w && y >= l.looks_y - 2.0f) {
        const auto row = static_cast<int>((y - (l.looks_y - 2.0f)) / kLookH);
        if (row < showcase_looks(s, g)) {
            index = row;
            return ShowcaseHit::Look;
        }
    }
    return ShowcaseHit::None;
}

} // namespace wof::game
