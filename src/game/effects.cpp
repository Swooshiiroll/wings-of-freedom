#include "game/effects.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "core/dither.hpp"
#include "core/iso.hpp"

namespace wof::game {
namespace {

constexpr int kSides = 20;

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

void Effects::add(const std::vector<Event>& events, float blast_radius_u) {
    for (const Event& e : events) {
        switch (e.kind) {
        case EventKind::RoundGround:
            puffs_.push_back(Mark{e.x, e.y, 0.0f, 1.5f});
            break;
        case EventKind::Blast: {
            // A blast event carries its radius (bombs differ by weight).
            const float radius = e.damage > 0.0f ? e.damage : blast_radius_u;
            booms_.push_back(Mark{e.x, e.y, 0.0f, radius});
            scorches_.push_back(Mark{e.x, e.y, 0.0f, std::max(4.0f, radius * 0.4f)});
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
    // A flame disc's size in u; the ribbons are sized as they're drawn.
    smoke_.push_back(Mark{x, y, 0.0f, 1.8f * (0.6f + 1.0f * strength), z, kind, strength});
}

void Effects::explode(float x, float y, float z, float size) {
    booms_.push_back(Mark{x, y, 0.0f, size, z});
    if (z <= 1.0f) {
        scorches_.push_back(Mark{x, y, 0.0f, size * 0.5f});
    }
}

void Effects::tick(float dt, float scorch_fade_s) {
    age(puffs_, dt, kPuffS);
    age(booms_, dt, kBoomS);
    age(scorches_, dt, scorch_fade_s);
    age(sparks_, dt, kSparkS);
    age(flak_, dt, kFlakS);
    for (Mark& m : smoke_) {
        m.age += dt;
    }
    std::erase_if(smoke_, [](const Mark& m) {
        return m.age >= (m.kind == Trail::Spray   ? kSprayS
                         : m.kind == Trail::Flame ? kFlameS
                                                  : kSmokeS);
    });
}

void Effects::clear() {
    puffs_.clear();
    booms_.clear();
    scorches_.clear();
    smoke_.clear();
    sparks_.clear();
    flak_.clear();
}

void Effects::draw_ground(SDL_Renderer* r, const ViewXf& xf, float scorch_fade_s) const {
    for (const Mark& m : scorches_) {
        const float left = 1.0f - m.age / std::max(0.1f, scorch_fade_s);
        fill_ground_disc(r, xf, m.x, m.y, 0.0f, m.size,
                         SDL_FColor{0.10f, 0.08f, 0.06f, 0.55f * left});
        fill_ground_disc(r, xf, m.x, m.y, 0.0f, m.size * 0.55f,
                         SDL_FColor{0.05f, 0.04f, 0.03f, 0.6f * left});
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
        if (m.kind == Trail::Flame) {
            continue; // drawn over the planes: draw_fire
        }
        const bool spray = m.kind == Trail::Spray;
        const float t = m.age / (spray ? kSprayS : kSmokeS);
        // Fuel spray is a thinner ribbon; heavier damage makes heavier smoke.
        const float thickness = spray ? 0.45f + 0.25f * m.strength : 0.7f + 0.4f * m.strength;
        const RibbonPuff puff = ribbon_puff(t, thickness);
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

void Effects::draw_air(SDL_Renderer* r, const ViewXf& xf) const {
    for (const Mark& m : puffs_) {
        const float left = 1.0f - m.age / kPuffS;
        fill_ground_disc(r, xf, m.x, m.y, m.age * 6.0f, m.size + m.age * 4.0f,
                         SDL_FColor{0.80f, 0.70f, 0.52f, 0.85f * left});
    }
    draw_ribbons(r, xf);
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

void Effects::draw_fire(SDL_Renderer* r, const ViewXf& xf) const {
    // Yellow-white at the engine, through orange to a dull red as it's left behind.
    for (const Mark& m : smoke_) {
        if (m.kind != Trail::Flame) {
            continue;
        }
        const float t = m.age / kFlameS;
        const SDL_FColor c{1.0f - 0.25f * t, 0.80f - 0.62f * t, 0.30f - 0.24f * t, 1.0f - 0.5f * t};
        fill_ground_disc(r, xf, m.x, m.y, m.z, m.size * (1.0f - 0.45f * t), c);
        if (t < 0.3f) {
            fill_ground_disc(r, xf, m.x, m.y, m.z, m.size * 0.45f,
                             SDL_FColor{1.0f, 0.96f, 0.66f, 1.0f});
        }
    }
}

} // namespace wof::game
