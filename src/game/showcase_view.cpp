#include "game/showcase_view.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "core/fighter.hpp"
#include "core/raster.hpp"
#include "core/unlocks.hpp"

namespace wof::game {
namespace {

constexpr float kGlyph = 8.0f;  // the debug font's character size
constexpr float kRowH = 12.0f;  // a plane's row
constexpr float kLookH = 30.0f; // a look's three lines

constexpr SDL_Color kTitle{255, 236, 170, 255};
constexpr SDL_Color kText{236, 232, 200, 255};
constexpr SDL_Color kDim{140, 140, 128, 255};
constexpr SDL_Color kOff{84, 88, 90, 255}; // locked
constexpr SDL_Color kGood{150, 210, 130, 255};

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x), std::floor(y), s.c_str());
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

[[nodiscard]] std::string upper(std::string_view s) {
    std::string out(s);
    for (char& c : out) {
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
    }
    return out;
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
};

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
    l.panel_h = std::floor((h - 46.0f - 28.0f) * 0.55f);
    l.looks_y = l.panel_y + l.panel_h + 8.0f;
    return l;
}

// A look's three lines, each short enough for the panel: its kind and whether it's on, unlocked or
// locked; its name and year; and, locked, what it takes and your best.
void look_lines(const PlaneProgress& p, PlaneId plane, Look look, std::string& first,
                std::string& second, std::string& third) {
    const LookInfo info = look_info(plane, look);
    const char* kind = look == Look::Plain  ? "PLAIN"
                       : look == Look::Tour ? "TOUR COMPLETE"
                       : experte(plane)     ? "EXPERTE"
                                            : "ACE";
    const char* state = p.look == look ? "EQUIPPED" : owns_look(p, look) ? "UNLOCKED" : "LOCKED";
    first = std::string(kind) + " - " + state;
    second.clear();
    third.clear();
    if (look != Look::Plain) {
        second = std::string(info.name);
        if (info.year > 0) {
            second += ", " + std::to_string(info.year);
        }
    }
    if (!owns_look(p, look)) {
        third = goal_text(p, plane, look);
    }
}

} // namespace

ShowcaseArt::~ShowcaseArt() {
    clear();
}

void ShowcaseArt::clear() noexcept {
    for (auto& [key, p] : made_) {
        if (p.texture != nullptr) {
            SDL_DestroyTexture(p.texture);
        }
    }
    made_.clear();
}

ShowcaseArt::Profile ShowcaseArt::profile(ModelId id, Look look, int max_w, int max_h) {
    const auto key = std::make_tuple(id, look, max_w, max_h);
    const auto found = made_.find(key);
    if (found != made_.end()) {
        return found->second;
    }
    const std::vector<Block> model = plane_model(id, look);
    // The model's reach from its origin, along (y) and up and down (z): the side view's.
    float reach = 1.0f;
    float along = 1.0f;
    float tall = 1.0f;
    float lo_y = 0.0f;
    float hi_y = 0.0f;
    float lo_z = 0.0f;
    float hi_z = 0.0f;
    for (const Block& b : model) {
        for (const Vec3& c : b.corners) {
            reach = std::max({reach, std::abs(c.y), std::abs(c.z)});
            lo_y = std::min(lo_y, c.y);
            hi_y = std::max(hi_y, c.y);
            lo_z = std::min(lo_z, c.z);
            hi_z = std::max(hi_z, c.z);
        }
    }
    along = std::max(1.0f, hi_y - lo_y);
    tall = std::max(1.0f, hi_z - lo_z);
    // A whole number of pixels to the u, as big as fits: crisp pixel art.
    const int px = std::max(1, static_cast<int>(std::min(static_cast<float>(max_w - 4) / along,
                                                         static_cast<float>(max_h - 4) / tall)));
    const int size = static_cast<int>(std::ceil(reach * static_cast<float>(px))) * 2 + 8;
    const float mid = static_cast<float>(size) * 0.5f;
    const Sprite s =
        render_ortho(model, OrthoView::Side, size, size, mid, mid, static_cast<float>(px));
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
    made_.emplace(key, p);
    return p;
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
    const std::string nation = upper(nation_name(nation_of(s)));
    centred(r, w * 0.5f, 30.0f, "<  " + nation + "  >", s.in_looks ? kDim : kText);

    // The planes you own.
    const std::vector<int> steps = owned_steps(s, g);
    const FighterLine line = fighter_line(nation_of(s));
    for (std::size_t i = 0; i < steps.size(); ++i) {
        const float y = l.list_y + static_cast<float>(i) * kRowH;
        const int step = steps[i];
        const bool lit = step == s.plane;
        if (lit) {
            const SDL_FRect bar{l.list_x, y - 2.0f, l.list_w, kRowH - 1.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 120, s.in_looks ? 30 : 60);
            SDL_RenderFillRect(r, &bar);
        }
        const PlaneId id = line[static_cast<std::size_t>(step)];
        text(r, l.list_x + 4.0f, y, upper(model_name(id)), lit ? kTitle : kText);
    }

    // The lit plane, large, in the look shown.
    const PlaneId plane = showcase_plane(s);
    const SDL_FRect panel{l.panel_x, l.panel_y, l.panel_w, l.panel_h};
    SDL_SetRenderDrawColor(r, 46, 58, 70, 255);
    SDL_RenderFillRect(r, &panel);
    const ShowcaseArt::Profile p =
        art.profile(plane_type(plane).model, showcase_shown(s, g), static_cast<int>(l.panel_w),
                    static_cast<int>(l.panel_h));
    if (p.texture != nullptr) {
        const SDL_FRect dst{std::floor(l.panel_x + (l.panel_w - static_cast<float>(p.w)) * 0.5f),
                            std::floor(l.panel_y + (l.panel_h - static_cast<float>(p.h)) * 0.5f),
                            static_cast<float>(p.w), static_cast<float>(p.h)};
        SDL_RenderTexture(r, p.texture, nullptr, &dst);
    }
    text(r, l.panel_x + 4.0f, l.panel_y + 4.0f, upper(plane_type(plane).name), kText);

    // Its looks.
    const NationProgress& n = progress_of(s, g);
    const PlaneProgress& pp = n.planes[static_cast<std::size_t>(std::max(0, s.plane))];
    for (int i = 0; i < showcase_looks(s); ++i) {
        const auto look = static_cast<Look>(i);
        const float y = l.looks_y + static_cast<float>(i) * kLookH;
        const bool lit = s.in_looks && i == s.look;
        if (lit) {
            const SDL_FRect bar{l.panel_x, y - 2.0f, l.panel_w, kLookH - 2.0f};
            SDL_SetRenderDrawColor(r, 255, 220, 120, 60);
            SDL_RenderFillRect(r, &bar);
        }
        std::string first;
        std::string second;
        std::string third;
        look_lines(pp, plane, look, first, second, third);
        const bool open = owns_look(pp, look);
        text(r, l.panel_x + 2.0f, y, first,
             !open             ? kOff
             : pp.look == look ? kGood
             : lit             ? kTitle
                               : kText);
        text(r, l.panel_x + 2.0f, y + 9.0f, second, open ? kText : kDim);
        text(r, l.panel_x + 2.0f, y + 18.0f, third, kDim); // what a locked one takes
    }

    centred(r, w * 0.5f, h - 14.0f,
            s.in_looks ? "UP/DOWN: PAINT   ENTER: EQUIP   ESC: PLANES"
                       : "UP/DOWN: PLANE   LEFT/RIGHT: NATION   ENTER: PAINT   ESC: BACK",
            kDim);
}

bool showcase_hit(const Showcase& s, const Progress& g, int view_w, int view_h, float x, float y,
                  bool& look, int& index) {
    const Layout l = layout_of(view_w, view_h);
    if (x >= l.list_x && x < l.list_x + l.list_w && y >= l.list_y - 2.0f) {
        const std::vector<int> steps = owned_steps(s, g);
        const auto row = static_cast<std::size_t>((y - (l.list_y - 2.0f)) / kRowH);
        if (row < steps.size()) {
            look = false;
            index = steps[row];
            return true;
        }
    }
    if (x >= l.panel_x && x < l.panel_x + l.panel_w && y >= l.looks_y - 2.0f) {
        const auto row = static_cast<int>((y - (l.looks_y - 2.0f)) / kLookH);
        if (row < showcase_looks(s)) {
            look = true;
            index = row;
            return true;
        }
    }
    return false;
}

} // namespace wof::game
