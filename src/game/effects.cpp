#include "game/effects.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <numbers>
#include <utility>
#include <vector>

#include "core/dither.hpp"
#include "core/hash.hpp"
#include "core/iso.hpp"
#include "core/planes.hpp"
#include "core/wreck_fx.hpp"

namespace wof::game {
namespace {

constexpr int kSides = 20;

// A picture lying on the ground as a texture: it shrinks smoothly with the ground as you climb.
// Nullptr if it couldn't be made.
[[nodiscard]] SDL_Texture* ground_texture(SDL_Renderer* r, const Picture& pic) {
    if (pic.w <= 0 || pic.h <= 0) {
        return nullptr;
    }
    SDL_Texture* t =
        SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, pic.w, pic.h);
    if (t != nullptr) {
        SDL_UpdateTexture(t, nullptr, pic.pixels.data(), pic.w * 4);
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
        SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    }
    return t;
}

void destroy(SDL_Texture*& t) noexcept {
    if (t != nullptr) {
        SDL_DestroyTexture(t);
        t = nullptr;
    }
}

[[nodiscard]] SDL_FPoint at(const ViewXf& xf, float x, float y, float z) noexcept {
    const ScreenPt p = xf.at(x, y, z);
    return {p.x, p.y};
}

[[nodiscard]] std::array<SDL_FPoint, kSides + 1> circle(const ViewXf& xf, float x, float y, float z,
                                                        float radius) noexcept {
    std::array<SDL_FPoint, kSides + 1> pts{};
    for (int i = 0; i <= kSides; ++i) {
        const float a = static_cast<float>(i) * 2.0f * std::numbers::pi_v<float> / kSides;
        pts[static_cast<std::size_t>(i)] =
            at(xf, x + std::cos(a) * radius, y + std::sin(a) * radius, z);
    }
    return pts;
}

template <typename Marks> void age(Marks& marks, float dt, float life) {
    for (auto& m : marks) {
        m.age += dt;
    }
    std::erase_if(marks, [life](const auto& m) { return m.age >= life; });
}

} // namespace

void fill_ground_disc(SDL_Renderer* r, const ViewXf& xf, float x, float y, float z, float radius,
                      SDL_FColor colour) {
    const auto pts = circle(xf, x, y, z, radius);
    const SDL_FPoint centre = at(xf, x, y, z);
    std::array<SDL_Vertex, kSides * 3> v{};
    for (int i = 0; i < kSides; ++i) {
        const auto k = static_cast<std::size_t>(i);
        v[k * 3] = SDL_Vertex{centre, colour, {0.0f, 0.0f}};
        v[k * 3 + 1] = SDL_Vertex{pts[k], colour, {0.0f, 0.0f}};
        v[k * 3 + 2] = SDL_Vertex{pts[k + 1], colour, {0.0f, 0.0f}};
    }
    SDL_RenderGeometry(r, nullptr, v.data(), static_cast<int>(v.size()), nullptr, 0);
}

void ground_ring(SDL_Renderer* r, const ViewXf& xf, float x, float y, float z, float radius,
                 SDL_FColor colour) {
    const auto pts = circle(xf, x, y, z, radius);
    SDL_SetRenderDrawColorFloat(r, colour.r, colour.g, colour.b, colour.a);
    SDL_RenderLines(r, pts.data(), static_cast<int>(pts.size()));
}

void Effects::add(const std::vector<Event>& events, float blast_radius_u, int crater_max) {
    for (const Event& e : events) {
        switch (e.kind) {
        case EventKind::RoundGround:
            puffs_.push_back(Mark{e.x, e.y, 0.0f, 1.5f});
            break;
        case EventKind::Blast: {
            // A blast event carries its radius (bombs differ by weight).
            const float radius = e.damage > 0.0f ? e.damage : blast_radius_u;
            blasts_.push_back(
                Burst{e.x, e.y, 0.0f, radius,
                      static_cast<std::uint32_t>(hash2(fired_++, static_cast<int>(std::lround(e.x)),
                                                       static_cast<int>(std::lround(e.y)), 77))});
            craters_.set_most(crater_max);
            craters_.add(e.x, e.y, radius, blasts_.back().seed);
            break;
        }
        case EventKind::RoundHitPlane:
            sparks_.push_back(Mark{e.x, e.y, 0.0f, 1.5f, e.z});
            break;
        case EventKind::FlakBurst: // damage: the burst's radius
            flak_.push_back(Mark{e.x, e.y, 0.0f, e.damage, e.z});
            break;
        default:
            break;
        }
    }
}

void Effects::trail(float x, float y, float z, Trail kind, float strength) {
    smoke_.push_back(Mark{x, y, 0.0f, 0.0f, z, kind, strength}); // sized as it's drawn
}

void Effects::explode(float x, float y, float z, float size) {
    booms_.push_back(Mark{x, y, 0.0f, size, z});
}

void Effects::crash(const CrashSite& site, int most) {
    add_site(site, most, true);
}

void Effects::place_wreck(const CrashSite& site, int most) {
    add_site(site, most, false);
}

void Effects::add_site(const CrashSite& site, int most, bool blast) {
    wrecks_.set_most(most);
    // Its pictures now (a few milliseconds, once): the blast goes off over the middle of the
    // wreck's body, which they find.
    SiteArt art;
    art.pictures = site_pictures(site);
    art.w = art.pictures.ground.w;
    art.h = art.pictures.ground.h;
    art.origin_x = art.pictures.origin_x;
    art.origin_y = art.pictures.origin_y;
    const WreckPatch patch = art.pictures.patch;
    const std::uint32_t id = wrecks_.add(site);
    site_art_[id] = std::move(art);
    if (blast) {
        // The bombs' blast, sized by the plane, seeded as theirs are.
        const float bx = site.x + patch.dx;
        const float by = site.y + patch.dy;
        blasts_.push_back(
            Burst{bx, by, 0.0f, crash_blast_radius(plane_type(site.plane).size),
                  static_cast<std::uint32_t>(hash2(fired_++, static_cast<int>(std::lround(bx)),
                                                   static_cast<int>(std::lround(by)), 77))});
    }
}

void Effects::drop_gone_sites() noexcept {
    for (auto it = site_art_.begin(); it != site_art_.end();) {
        if (wrecks_.holds(it->first)) {
            ++it;
            continue;
        }
        destroy(it->second.ground);
        destroy(it->second.wreck);
        it = site_art_.erase(it);
    }
}

void Effects::tick(float dt) {
    age(puffs_, dt, kPuffS);
    age(booms_, dt, kBoomS);
    age(blasts_, dt, kBlastS);
    craters_.tick(dt);
    wrecks_.tick(dt);
    drop_gone_sites();
    age(sparks_, dt, kSparkS);
    age(flak_, dt, kFlakS);
    for (Mark& m : smoke_) {
        m.age += dt;
    }
    std::erase_if(smoke_, [](const Mark& m) {
        return m.age >= (m.kind == Trail::Spray ? kSprayS : kSmokeS);
    });
}

void Effects::clear() {
    puffs_.clear();
    booms_.clear();
    blasts_.clear();
    craters_.clear();
    wrecks_.clear();
    release();
    site_art_.clear();
    smoke_.clear();
    sparks_.clear();
    flak_.clear();
}

void Effects::release() noexcept {
    for (auto& [key, t] : crater_textures_) {
        destroy(t.texture);
    }
    crater_textures_.clear();
    // A site's art keeps its size and origin; its textures are made again (from its pictures,
    // worked out again) if it's drawn after this.
    for (auto& [id, art] : site_art_) {
        destroy(art.ground);
        destroy(art.wreck);
    }
    destroy(site_air_texture_);
}

const Effects::CraterTexture& Effects::crater_texture(SDL_Renderer* r, const Crater& c) const {
    std::uint32_t radius_bits = 0;
    std::memcpy(&radius_bits, &c.radius_u, sizeof radius_bits);
    const std::uint64_t key = (static_cast<std::uint64_t>(c.seed) << 32u) | radius_bits;
    const auto found = crater_textures_.find(key);
    if (found != crater_textures_.end()) {
        return found->second;
    }
    CraterTexture t;
    const Picture pic = crater_picture(c.radius_u, c.seed);
    t.w = pic.w;
    t.h = pic.h;
    // A crater is part of the ground, so it shrinks smoothly with it as you climb.
    t.texture = ground_texture(r, pic);
    return crater_textures_.emplace(key, t).first->second;
}

Effects::SiteArt& Effects::site_art(SDL_Renderer* r, const CrashSite& s, int step) const {
    SiteArt& art = site_art_[s.id];
    if (art.ground != nullptr && art.wreck != nullptr) {
        return art;
    }
    if (art.pictures.empty()) {
        art.pictures = site_pictures(s); // let go after release(): the same again
        art.w = art.pictures.ground.w;
        art.h = art.pictures.ground.h;
        art.origin_x = art.pictures.origin_x;
        art.origin_y = art.pictures.origin_y;
    }
    destroy(art.ground);
    destroy(art.wreck);
    art.ground = ground_texture(r, art.pictures.ground);
    art.wreck = ground_texture(r, art.pictures.wreck);
    art.char_step = 0; // the pictures' wreck is its paint
    if (art.ground != nullptr && art.wreck != nullptr) {
        // On the GPU now; what it burns from stays.
        art.pictures.ground = Picture{};
        art.pictures.wreck = Picture{};
    }
    if (step > 0 && art.wreck != nullptr) {
        char_site(art, s, step); // charred to its age from the first frame it's seen
    }
    return art;
}

void Effects::char_site(SiteArt& art, const CrashSite& s, int step) const {
    if (!art.pictures.burn.can_char()) {
        // Let go once it was a shell (the tuning has since made its fire longer): the same again.
        art.pictures.burn = site_pictures(s).burn;
    }
    const Picture pic = site_wreck_layer(art.pictures, wreck_char_at_step(step));
    if (art.wreck != nullptr && pic.w == art.w && pic.h == art.h && !pic.pixels.empty()) {
        SDL_UpdateTexture(art.wreck, nullptr, pic.pixels.data(), pic.w * 4);
    }
    art.char_step = step;
    if (step >= kWreckCharSteps) {
        // A burnt shell, and it stays one: what it was baked from can go (its flames stay, to
        // draw the fire's last seconds).
        art.pictures.burn.bits = Picture{};
        art.pictures.burn.wreck = Wreck{};
    }
}

SDL_FRect Effects::site_rect(const SiteArt& art, const CrashSite& s, const ViewXf& xf,
                             float scale) noexcept {
    const ScreenPt at = xf.at(s.x, s.y, 0.0f);
    return {std::round(at.x - static_cast<float>(art.origin_x) * scale),
            std::round(at.y - static_cast<float>(art.origin_y) * scale),
            static_cast<float>(art.w) * scale, static_cast<float>(art.h) * scale};
}

void Effects::draw_ground(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const {
    const float scale = xf.scale_at(0.0f);
    int out_w = 0;
    int out_h = 0;
    SDL_GetCurrentRenderOutputSize(r, &out_w, &out_h);
    // Where each crash site lies on screen this frame: its two layers share one rectangle, its
    // top-left on a whole pixel like a crater's, so they line up at every scale. Those off the
    // screen aren't drawn (nor their textures made yet).
    struct Placed {
        const CrashSite* site = nullptr;
        SDL_FRect dst{};
        float depth = 0.0f; // its screen height on the ground, for back to front
        int step = 0;       // how charred its wreck should be now
    };
    std::vector<Placed> sites;
    for (const CrashSite& s : wrecks_.sites()) {
        const auto found = site_art_.find(s.id);
        if (found == site_art_.end()) {
            continue;
        }
        const SDL_FRect dst = site_rect(found->second, s, xf, scale);
        if (dst.x > static_cast<float>(out_w) || dst.y > static_cast<float>(out_h) ||
            dst.x + dst.w < 0.0f || dst.y + dst.h < 0.0f) {
            continue;
        }
        sites.push_back({&s, dst, to_screen(s.x, s.y).y, wreck_char_step(s.age_s, fx.fire_s)});
    }
    // The wrecks on screen char with their age, a step at a time, a few bakes a frame at most.
    int bakes = kCharBakesPerFrame;
    for (const Placed& p : sites) {
        SiteArt& art = site_art(r, *p.site, p.step);
        if (p.step != art.char_step && bakes > 0 && art.wreck != nullptr) {
            char_site(art, *p.site, p.step);
            --bakes;
        }
    }
    const auto draw_layer = [&](const Placed& p, bool standing) {
        const SiteArt& art = site_art(r, *p.site, p.step);
        SDL_Texture* t = standing ? art.wreck : art.ground;
        if (t == nullptr) {
            return;
        }
        SDL_SetTextureAlphaMod(
            t, static_cast<Uint8>(std::lround(255.0f * WreckField::alpha(*p.site))));
        SDL_RenderTexture(r, t, nullptr, &p.dst);
    };
    // The sites' burnt patches and furrows, flat on the ground (core/wreck_fx.hpp).
    for (const Placed& p : sites) {
        draw_layer(p, false);
    }
    // The craters, as pictures: the pit, the raised rim, the scorch streaks (core/crater.hpp).
    for (const Crater& c : craters_.craters()) {
        const CraterTexture& t = crater_texture(r, c);
        if (t.texture == nullptr) {
            continue;
        }
        const ScreenPt at = xf.at(c.x, c.y, 0.0f);
        const float w = static_cast<float>(t.w) * scale;
        const float h = static_cast<float>(t.h) * scale;
        const SDL_FRect dst{std::round(at.x - w * 0.5f), std::round(at.y - h * 0.5f), w, h};
        SDL_SetTextureAlphaMod(t.texture,
                               static_cast<Uint8>(std::lround(255.0f * CraterField::alpha(c))));
        SDL_RenderTexture(r, t.texture, nullptr, &dst);
    }
    // The wrecks and their bits, standing on all that, from the back (the top of the screen)
    // forward; the oldest first where they tie.
    std::stable_sort(sites.begin(), sites.end(),
                     [](const Placed& a, const Placed& b) { return a.depth < b.depth; });
    for (const Placed& p : sites) {
        draw_layer(p, true);
    }
}

void Effects::draw_ribbons(SDL_Renderer* r, const ViewXf& xf) const {
    // The pattern is fixed to the world as it passes at your height.
    const ScreenPt anchor = xf.at(0.0f, 0.0f, xf.eye_z);
    const int ax = static_cast<int>(std::lround(anchor.x));
    const int ay = static_cast<int>(std::lround(anchor.y));
    std::vector<SDL_FRect> over;
    std::vector<SDL_FRect> under;
    for (const Mark& m : smoke_) { // oldest first, so newer smoke lies on top
        const bool spray = m.kind == Trail::Spray;
        const float t = m.age / (spray ? kSprayS : kSmokeS);
        // Heavier damage makes heavier smoke; the spray's ribbon grows with the leak.
        const RibbonPuff puff =
            spray ? spray_puff(t, m.strength) : ribbon_puff(t, 0.7f + 0.4f * m.strength);
        const ScreenPt c = xf.at(m.x, m.y, m.z + t * 6.0f);
        SDL_Color light{147, 147, 140, 255}; // grey: a damaged engine
        SDL_Color dark{105, 106, 100, 255};
        if (m.kind == Trail::Black) {
            light = SDL_Color{48, 43, 38, 255};
            dark = SDL_Color{22, 20, 18, 255};
        } else if (spray) {
            light = SDL_Color{222, 228, 238, 255};
            dark = SDL_Color{180, 190, 206, 255};
        }
        over.clear();
        under.clear();
        ribbon_pixels(
            static_cast<int>(std::lround(c.x)), static_cast<int>(std::lround(c.y)),
            puff.radius * xf.scale_at(m.z), puff.cover, ax, ay, [&](int x, int y, bool low) {
                (low ? under : over)
                    .push_back({static_cast<float>(x), static_cast<float>(y), 1.0f, 1.0f});
            });
        SDL_SetRenderDrawColor(r, light.r, light.g, light.b, 255);
        SDL_RenderFillRects(r, over.data(), static_cast<int>(over.size()));
        SDL_SetRenderDrawColor(r, dark.r, dark.g, dark.b, 255);
        SDL_RenderFillRects(r, under.data(), static_cast<int>(under.size()));
    }
}

void Effects::draw_blasts(SDL_Renderer* r, const ViewXf& xf) const {
    // The dither is fixed to the world as it passes at your height, like the smoke's.
    const ScreenPt anchor = xf.at(0.0f, 0.0f, xf.eye_z);
    const int ax = static_cast<int>(std::lround(anchor.x));
    const int ay = static_cast<int>(std::lround(anchor.y));
    constexpr int kMidX = 128; // where a blast's ground point lies in the scratch canvas
    constexpr int kMidY = 192;
    std::vector<std::pair<Colour, SDL_FRect>> fill;
    for (const Burst& b : blasts_) {
        const BlastShape shape = blast_shape(b.radius, b.age, b.seed);
        if (shape.empty()) {
            continue;
        }
        const ScreenPt at = xf.at(b.x, b.y, 0.0f);
        const int ox = static_cast<int>(std::lround(at.x)) - kMidX; // the canvas's corner on screen
        const int oy = static_cast<int>(std::lround(at.y)) - kMidY;
        scratch_.clear(0);
        paint_blast(scratch_, shape, kMidX, kMidY, xf.scale_at(0.0f), ax - ox, ay - oy);
        fill.clear();
        for (int y = 0; y < scratch_.height(); ++y) {
            for (int x = 0; x < scratch_.width(); ++x) {
                const Colour c = scratch_.at(x, y);
                if ((c >> 24u) != 0u) {
                    fill.push_back({c, SDL_FRect{static_cast<float>(ox + x),
                                                 static_cast<float>(oy + y), 1.0f, 1.0f}});
                }
            }
        }
        std::sort(fill.begin(), fill.end(),
                  [](const auto& a, const auto& b2) { return a.first < b2.first; });
        std::vector<SDL_FRect> run;
        for (std::size_t i = 0; i < fill.size(); ++i) {
            run.push_back(fill[i].second);
            if (i + 1 == fill.size() || fill[i + 1].first != fill[i].first) {
                const Colour c = fill[i].first;
                SDL_SetRenderDrawColor(r, static_cast<Uint8>((c >> 16u) & 0xffu),
                                       static_cast<Uint8>((c >> 8u) & 0xffu),
                                       static_cast<Uint8>(c & 0xffu), 255);
                SDL_RenderFillRects(r, run.data(), static_cast<int>(run.size()));
                run.clear();
            }
        }
    }
}

ShakePx Effects::shake(float x, float y, float z, std::uint32_t tick) const {
    ShakePx best;
    for (const Burst& b : blasts_) {
        const float d = std::sqrt((x - b.x) * (x - b.x) + (y - b.y) * (y - b.y) + z * z);
        const ShakePx s = blast_shake(d, b.radius, b.age, tick);
        if (std::abs(s.x) + std::abs(s.y) > std::abs(best.x) + std::abs(best.y)) {
            best = s;
        }
    }
    return best;
}

void Effects::draw_site_air(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const {
    int out_w = 0;
    int out_h = 0;
    SDL_GetCurrentRenderOutputSize(r, &out_w, &out_h);
    if (wrecks_.sites().empty() || out_w <= 0 || out_h <= 0) {
        return;
    }
    const float scale = xf.scale_at(0.0f);
    // The sites still burning or smoking whose column is on screen, and the wreck's origin on
    // screen: where its layers put it, so the flames stay on it pixel for pixel as the view moves.
    struct Column {
        const CrashSite* site = nullptr;
        const SiteArt* art = nullptr;
        int cx = 0;
        int cy = 0;
        float depth = 0.0f;
    };
    std::vector<Column> columns;
    for (const CrashSite& s : wrecks_.sites()) {
        if (s.age_s >= fx.fire_s && s.age_s >= fx.smoke_s) {
            continue; // burnt out
        }
        const auto found = site_art_.find(s.id);
        if (found == site_art_.end()) {
            continue;
        }
        const SiteArt& art = found->second;
        const SDL_FRect dst = site_rect(art, s, xf, scale);
        // The column stands up to its full height over the wreck, its puffs swelling and drifting
        // east as they climb: within a box half again as tall, and as wide again to the east.
        const float tall =
            1.5f * wreck_smoke_full_u(plane_type(s.plane).size) * kModelHeightPxPerU * scale;
        if (dst.x - 0.25f * tall > static_cast<float>(out_w) ||
            dst.x + dst.w + 0.75f * tall < 0.0f || dst.y - tall > static_cast<float>(out_h) ||
            dst.y + dst.h < 0.0f) {
            continue;
        }
        columns.push_back(
            {&s, &art,
             static_cast<int>(std::lround(dst.x + static_cast<float>(art.origin_x) * scale)),
             static_cast<int>(std::lround(dst.y + static_cast<float>(art.origin_y) * scale)),
             to_screen(s.x, s.y).y});
    }
    if (columns.empty()) {
        return;
    }
    // From the back (the top of the screen) forward, as the wrecks are drawn.
    std::stable_sort(columns.begin(), columns.end(),
                     [](const Column& a, const Column& b) { return a.depth < b.depth; });
    if (site_air_texture_ == nullptr || site_air_.width() != out_w || site_air_.height() != out_h) {
        destroy(site_air_texture_);
        site_air_ = Canvas(out_w, out_h);
        site_air_texture_ = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888,
                                              SDL_TEXTUREACCESS_STREAMING, out_w, out_h);
        if (site_air_texture_ == nullptr) {
            return;
        }
        SDL_SetTextureScaleMode(site_air_texture_, SDL_SCALEMODE_NEAREST);
        SDL_SetTextureBlendMode(site_air_texture_, SDL_BLENDMODE_BLEND);
    }
    site_air_.clear(0);
    int x0 = out_w;
    int y0 = out_h;
    int x1 = -1;
    int y1 = -1;
    const auto plot = [&](int x, int y, Colour c) {
        if (x < 0 || y < 0 || x >= out_w || y >= out_h) {
            return;
        }
        site_air_.put(x, y, c);
        x0 = std::min(x0, x);
        y0 = std::min(y0, y);
        x1 = std::max(x1, x);
        y1 = std::max(y1, y);
    };
    for (const Column& col : columns) {
        const CrashSite& s = *col.site;
        const SiteBurn& burn = col.art->pictures.burn;
        // A site past the cap fading away: its smoke thins and its flames sink with it.
        const float alpha = WreckField::alpha(s);
        BlastShape smoke = wreck_smoke(plane_type(s.plane).size, burn.top_u, s.age_s, s.seed, fx);
        for (BlastPuff& p : smoke.puffs) {
            p.cover *= alpha;
        }
        // The column rises from the middle of the wreck's body, where the patch lies.
        const ScreenPt mid = to_screen(col.art->pictures.patch.dx, col.art->pictures.patch.dy);
        blast_pixels(smoke, col.cx + static_cast<int>(std::lround(mid.x * scale)),
                     col.cy + static_cast<int>(std::lround(mid.y * scale)), scale, col.cx, col.cy,
                     plot);
        WreckFire fire =
            wreck_fire(burn.flames, s.heading_deg, s.age_s, s.fire_head_start_s, s.seed, fx);
        if (alpha < 1.0f) {
            for (WreckFlame& f : fire.flames) {
                f.height_u *= alpha;
                f.width_u *= alpha;
            }
            // A flame sunk under a pixel goes out: it's never drawn smaller than one, which would
            // leave solid dots over a wreck that has all but faded.
            std::erase_if(fire.flames, [scale](const WreckFlame& f) {
                return f.height_u * kModelHeightPxPerU * scale < 1.0f;
            });
        }
        wreck_fire_pixels(fire, col.cx, col.cy, scale, plot);
    }
    if (x1 < x0 || y1 < y0) {
        return;
    }
    // Only what was painted goes up and is drawn.
    const SDL_Rect box{x0, y0, x1 - x0 + 1, y1 - y0 + 1};
    SDL_UpdateTexture(site_air_texture_, &box,
                      site_air_.pixels().data() +
                          static_cast<std::size_t>(y0) * static_cast<std::size_t>(out_w) +
                          static_cast<std::size_t>(x0),
                      out_w * 4);
    const SDL_FRect at{static_cast<float>(box.x), static_cast<float>(box.y),
                       static_cast<float>(box.w), static_cast<float>(box.h)};
    SDL_RenderTexture(r, site_air_texture_, &at, &at);
}

void Effects::draw_air(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const {
    for (const Mark& m : puffs_) {
        const float left = 1.0f - m.age / kPuffS;
        fill_ground_disc(r, xf, m.x, m.y, m.age * 6.0f, m.size + m.age * 4.0f,
                         SDL_FColor{0.80f, 0.70f, 0.52f, 0.85f * left});
    }
    // The crash sites' smoke and fire, under what's in the air and under the blasts going off.
    draw_site_air(r, xf, fx);
    draw_ribbons(r, xf);
    draw_blasts(r, xf);
    for (const Mark& m : booms_) {
        const float t = m.age / kBoomS; // 0..1
        if (t < 0.25f) {
            // The flash.
            fill_ground_disc(r, xf, m.x, m.y, m.z + 2.0f, m.size * (0.35f + t * 1.4f),
                             SDL_FColor{1.0f, 0.93f, 0.62f, 0.95f});
        }
        // Smoke rising, and the blast's edge running out to its full radius.
        fill_ground_disc(r, xf, m.x, m.y, m.z + t * 14.0f, m.size * (0.25f + 0.35f * t),
                         SDL_FColor{0.20f, 0.18f, 0.16f, 0.7f * (1.0f - t)});
        ground_ring(r, xf, m.x, m.y, m.z, m.size * t, SDL_FColor{1.0f, 0.62f, 0.25f, 1.0f - t});
    }
    // Heavy flak: a flash, then a black cloud that swells and fades.
    for (const Mark& m : flak_) {
        const float t = m.age / kFlakS;
        if (m.age < 0.08f) {
            fill_ground_disc(r, xf, m.x, m.y, m.z, m.size * 0.5f,
                             SDL_FColor{1.0f, 0.75f, 0.35f, 0.95f});
        }
        const SDL_FColor smoke{0.08f, 0.07f, 0.07f, 0.8f * (1.0f - t)};
        const float rad = m.size * (0.5f + 0.4f * t);
        fill_ground_disc(r, xf, m.x, m.y, m.z, rad, smoke);
        fill_ground_disc(r, xf, m.x - rad * 0.7f, m.y, m.z + 3.0f, rad * 0.7f, smoke);
        fill_ground_disc(r, xf, m.x + rad * 0.6f, m.y + rad * 0.4f, m.z - 2.0f, rad * 0.6f, smoke);
    }
    // Sparks where rounds strike a plane.
    for (const Mark& m : sparks_) {
        fill_ground_disc(r, xf, m.x, m.y, m.z, m.size, SDL_FColor{1.0f, 0.95f, 0.6f, 1.0f});
    }
}

} // namespace wof::game
