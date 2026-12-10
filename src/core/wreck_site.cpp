#include "core/wreck_site.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>

#include "core/hash.hpp"
#include "core/iso.hpp"
#include "core/raster.hpp"

namespace wof {
namespace {

constexpr float kDegToRad = std::numbers::pi_v<float> / 180.0f;
constexpr float kRadToDeg = 180.0f / std::numbers::pi_v<float>;
constexpr float kRoot2 = std::numbers::sqrt2_v<float>;

// Less than this across the ground in a tick, and the plane barely moved.
constexpr float kBarelyMovedU = 0.01f;

// A nose-down angle folded into 0..90: past the vertical it's as steep as the other side, and
// nose up is level.
[[nodiscard]] float below_level(float down_deg) noexcept {
    float d = std::remainder(down_deg, 360.0f); // -180..180
    if (d > 90.0f) {
        d = 180.0f - d;
    } else if (d < -90.0f) {
        d = -180.0f - d;
    }
    return std::clamp(d, 0.0f, 90.0f);
}

// Where a picture or a sprite goes, its top-left in pixels from the wreck's origin.
struct Place {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

void paste_pixels(Picture& onto, const std::vector<std::uint32_t>& pixels, int w, int h, int x,
                  int y) {
    for (int py = 0; py < h; ++py) {
        const int oy = y + py;
        if (oy < 0 || oy >= onto.h) {
            continue;
        }
        for (int px = 0; px < w; ++px) {
            const int ox = x + px;
            const std::uint32_t c =
                pixels[static_cast<std::size_t>(py) * static_cast<std::size_t>(w) +
                       static_cast<std::size_t>(px)];
            if (ox < 0 || ox >= onto.w || (c >> 24u) == 0u) {
                continue;
            }
            onto.pixels[static_cast<std::size_t>(oy) * static_cast<std::size_t>(onto.w) +
                        static_cast<std::size_t>(ox)] = c;
        }
    }
}

[[nodiscard]] Picture clear_of(int w, int h) {
    Picture p;
    p.w = std::max(0, w);
    p.h = std::max(0, h);
    p.pixels.assign(static_cast<std::size_t>(p.w) * static_cast<std::size_t>(p.h), Colour{0});
    return p;
}

// The part of `p` from (x0, y0), w x h.
[[nodiscard]] Picture cut(const Picture& p, int x0, int y0, int w, int h) {
    Picture out = clear_of(w, h);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            out.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) +
                       static_cast<std::size_t>(x)] =
                p.pixels[static_cast<std::size_t>(y0 + y) * static_cast<std::size_t>(p.w) +
                         static_cast<std::size_t>(x0 + x)];
        }
    }
    return out;
}

// A bit's own cell and sprite, as the crash sheet bakes it: big enough for a bomber's torn tail.
struct BitSprite {
    int cell = 40;
    Sprite sprite;
};
[[nodiscard]] BitSprite bake_bit(const WreckBit& bit) {
    float reach = 1.0f;
    for (const Block& b : bit.blocks) {
        for (const Vec3& c : b.corners) {
            reach = std::max({reach, std::abs(c.x), std::abs(c.y), c.z});
        }
    }
    BitSprite out;
    out.cell = std::max(40, 2 * static_cast<int>(std::ceil(1.8f * reach)) + 8);
    const auto mid = static_cast<float>(out.cell / 2);
    out.sprite = outlined_bit(bit.kind)
                     ? render_model(bit.blocks, bit.pose, out.cell, out.cell, mid, mid)
                     : render_model_plain(bit.blocks, bit.pose, out.cell, out.cell, mid, mid);
    return out;
}

} // namespace

float crash_angle_deg(const Body& b) noexcept {
    if (b.damage.going_down) {
        return below_level(-b.damage.dive_deg);
    }
    const float pitch = b.pitch_deg * kDegToRad;
    const float climb = b.sinking ? b.climb_u_s : b.speed_u_s * std::sin(pitch);
    const float across = b.speed_u_s * std::cos(pitch);
    if (std::hypot(climb, across) < kStillUps) {
        return below_level(-b.pitch_deg); // all but stopped: where its nose points
    }
    return below_level(std::atan2(-climb, across) * kRadToDeg);
}

float crash_heading_deg(const Body& before, const Body& after) noexcept {
    const float dx = after.x - before.x;
    const float dy = after.y - before.y;
    if (std::hypot(dx, dy) >= kBarelyMovedU) {
        return wrap_heading(std::atan2(dx, dy) * kRadToDeg);
    }
    return wrap_heading(after.damage.going_down ? after.damage.course_deg : after.heading_deg);
}

std::uint32_t lost_parts_mask(const Damage& d) noexcept {
    std::uint32_t lost = 0;
    if (d.left_wing <= 0.0f) {
        lost |= part_bit(Part::LeftWing);
    }
    if (d.right_wing <= 0.0f) {
        lost |= part_bit(Part::RightWing);
    }
    if (d.tail <= 0.0f) {
        lost |= part_bit(Part::Tail);
    }
    return lost;
}

std::uint32_t crash_seed(float x, float y, std::int64_t tick) noexcept {
    const std::uint64_t h =
        hash2(static_cast<std::uint64_t>(tick), static_cast<int>(std::lround(x)),
              static_cast<int>(std::lround(y)), 0xc4a5u);
    return static_cast<std::uint32_t>(h ^ (h >> 32u));
}

float crash_fire_head_start_s(const Damage& d) noexcept {
    float longest = 0.0f;
    for (std::size_t i = 0; i < d.burning.size(); ++i) {
        if (d.burning[i]) {
            longest = std::max(longest, d.burn_s[i]);
        }
    }
    return longest;
}

CrashSite crash_site(const Body& before, const Body& after, std::int64_t tick, float steep_deg,
                     float shallow_deg) noexcept {
    CrashSite s;
    s.plane = static_cast<PlaneId>(after.type);
    s.paint = after.look;
    s.x = after.x;
    s.y = after.y;
    s.heading_deg = crash_heading_deg(before, after);
    s.angle_deg = crash_angle_deg(after);
    s.parts = kAllParts & ~lost_parts_mask(after.damage);
    s.seed = crash_seed(after.x, after.y, tick);
    s.look = wreck_look(s.angle_deg, steep_deg, shallow_deg);
    s.fire_head_start_s = crash_fire_head_start_s(after.damage);
    return s;
}

void WreckField::set_most(int most) noexcept {
    most_ = std::max(1, most);
}

std::uint32_t WreckField::add(CrashSite site) {
    site.id = next_id_++;
    site.fading_s = -1.0f;
    list_.push_back(site);
    int staying = static_cast<int>(std::count_if(
        list_.begin(), list_.end(), [](const CrashSite& s) { return s.fading_s < 0.0f; }));
    // Past the limit the oldest start fading (the list is oldest first).
    for (CrashSite& s : list_) {
        if (staying <= most_) {
            break;
        }
        if (s.fading_s < 0.0f) {
            s.fading_s = 0.0f;
            --staying;
        }
    }
    return site.id;
}

void WreckField::tick(float dt) {
    for (CrashSite& s : list_) {
        s.age_s += dt;
        if (s.fading_s >= 0.0f) {
            s.fading_s += dt;
        }
    }
    std::erase_if(list_, [](const CrashSite& s) { return s.fading_s >= kWreckFadeS; });
}

bool WreckField::holds(std::uint32_t id) const noexcept {
    return std::any_of(list_.begin(), list_.end(), [id](const CrashSite& s) { return s.id == id; });
}

float WreckField::alpha(const CrashSite& s) noexcept {
    return s.fading_s < 0.0f ? 1.0f : std::clamp(1.0f - s.fading_s / kWreckFadeS, 0.0f, 1.0f);
}

SitePictures site_pictures(const CrashSite& site) {
    SitePictures out;
    const CrashWreck crash = crash_wreck(site.plane, site.look, site.angle_deg, site.heading_deg,
                                         site.parts, site.seed, site.paint);
    out.patch = wreck_patch(crash.wreck, site.heading_deg, plane_length_u(site.plane));
    const Picture patch = wreck_patch_picture(out.patch.radius_u, site.seed);
    const FurrowPicture furrow = drag_path_picture(crash.path, site.seed);

    // The bits, each in a cell of its own where it lies; the wreck in a picture with room all
    // round it (its blocks reach no farther than `reach` across the ground and `top` up or down).
    std::vector<BitSprite> bits;
    std::vector<Place> bit_places;
    for (const WreckBit& bit : crash.bits) {
        bits.push_back(bake_bit(bit));
        const int cell = bits.back().cell;
        bit_places.push_back({static_cast<int>(std::lround(kRoot2 * bit.dx)) - cell / 2,
                              static_cast<int>(std::lround(-0.5f * kRoot2 * bit.dy)) - cell / 2,
                              cell, cell});
    }
    float reach = 1.0f;
    float top = 1.0f;
    for (const Block& b : crash.wreck.blocks) {
        for (const Vec3& c : b.corners) {
            reach = std::max(reach, std::hypot(c.x, c.y));
            top = std::max(top, std::abs(c.z));
        }
    }
    const int half_w = static_cast<int>(std::ceil(kRoot2 * reach)) + 4;
    const int half_h =
        static_cast<int>(std::ceil(0.5f * kRoot2 * reach + kModelHeightPxPerU * top)) + 4;
    const Sprite wreck =
        render_model(crash.wreck.blocks, wreck_pose(site.heading_deg), 2 * half_w, 2 * half_h,
                     static_cast<float>(half_w), static_cast<float>(half_h));
    const Place wreck_place{-half_w, -half_h, 2 * half_w, 2 * half_h};
    const Place patch_place{static_cast<int>(std::lround(kRoot2 * out.patch.dx)) - patch.w / 2,
                            static_cast<int>(std::lround(-0.5f * kRoot2 * out.patch.dy)) -
                                patch.h / 2,
                            patch.w, patch.h};
    const Place furrow_place{-furrow.origin_x, -furrow.origin_y, furrow.pic.w, furrow.pic.h};

    // One frame round all of it.
    int x0 = wreck_place.x;
    int y0 = wreck_place.y;
    int x1 = wreck_place.x + wreck_place.w;
    int y1 = wreck_place.y + wreck_place.h;
    const auto take = [&](const Place& p) {
        if (p.w <= 0 || p.h <= 0) {
            return;
        }
        x0 = std::min(x0, p.x);
        y0 = std::min(y0, p.y);
        x1 = std::max(x1, p.x + p.w);
        y1 = std::max(y1, p.y + p.h);
    };
    take(patch_place);
    take(furrow_place);
    for (const Place& p : bit_places) {
        take(p);
    }
    --x0; // and a clear pixel all round
    --y0;
    ++x1;
    ++y1;
    Picture ground = clear_of(x1 - x0, y1 - y0);
    Picture standing = clear_of(x1 - x0, y1 - y0);
    // In the sheet's order: the patch, the furrow; the bits, then the wreck.
    paste_pixels(ground, patch.pixels, patch.w, patch.h, patch_place.x - x0, patch_place.y - y0);
    if (!furrow.empty()) {
        paste_pixels(ground, furrow.pic.pixels, furrow.pic.w, furrow.pic.h, furrow_place.x - x0,
                     furrow_place.y - y0);
    }
    for (std::size_t i = 0; i < bits.size(); ++i) {
        const Sprite& s = bits[i].sprite;
        paste_pixels(standing, s.pixels, s.w, s.h, bit_places[i].x - x0, bit_places[i].y - y0);
    }
    Picture bits_alone = standing; // what doesn't char, to bake the charred wreck over again
    paste_pixels(standing, wreck.pixels, wreck.w, wreck.h, wreck_place.x - x0, wreck_place.y - y0);

    // What it needs as it burns.
    out.burn.wreck = crash.wreck;
    out.burn.wreck_half_w = half_w;
    out.burn.wreck_half_h = half_h;
    out.burn.heading_deg = site.heading_deg;
    out.burn.flames = wreck_flame_sites(crash.wreck, plane_length_u(site.plane), site.seed);
    out.burn.top_u = wreck_extent(crash.wreck).top_u;

    // Cut both down to what's drawn on either, with a clear pixel round it (so the edge shrinks
    // cleanly), keeping them the same size.
    int cx0 = ground.w;
    int cy0 = ground.h;
    int cx1 = -1;
    int cy1 = -1;
    for (int y = 0; y < ground.h; ++y) {
        for (int x = 0; x < ground.w; ++x) {
            const std::size_t i = static_cast<std::size_t>(y) * static_cast<std::size_t>(ground.w) +
                                  static_cast<std::size_t>(x);
            if ((ground.pixels[i] >> 24u) != 0u || (standing.pixels[i] >> 24u) != 0u) {
                cx0 = std::min(cx0, x);
                cy0 = std::min(cy0, y);
                cx1 = std::max(cx1, x);
                cy1 = std::max(cy1, y);
            }
        }
    }
    if (cx1 < 0) {
        out.ground = clear_of(1, 1);
        out.wreck = clear_of(1, 1);
        out.burn.bits = clear_of(1, 1);
        out.burn.wreck_x = wreck_place.x - x0 - 1; // nothing of it lands in the 1 x 1 layer
        out.burn.wreck_y = wreck_place.y - y0 - 1;
        out.origin_x = 0;
        out.origin_y = 0;
        return out;
    }
    cx0 = std::max(0, cx0 - 1);
    cy0 = std::max(0, cy0 - 1);
    cx1 = std::min(ground.w - 1, cx1 + 1);
    cy1 = std::min(ground.h - 1, cy1 + 1);
    out.ground = cut(ground, cx0, cy0, cx1 - cx0 + 1, cy1 - cy0 + 1);
    out.wreck = cut(standing, cx0, cy0, cx1 - cx0 + 1, cy1 - cy0 + 1);
    out.burn.bits = cut(bits_alone, cx0, cy0, cx1 - cx0 + 1, cy1 - cy0 + 1);
    out.burn.wreck_x = wreck_place.x - x0 - cx0;
    out.burn.wreck_y = wreck_place.y - y0 - cy0;
    out.origin_x = -x0 - cx0;
    out.origin_y = -y0 - cy0;
    return out;
}

Picture site_wreck_layer(const SitePictures& pictures, float char01) {
    const SiteBurn& b = pictures.burn;
    if (!b.can_char()) {
        return {};
    }
    // Baked as site_pictures bakes it, the wreck's blocks charred: the same picture at 0.
    Picture out = b.bits;
    const Sprite wreck =
        render_model(char01 > 0.0f ? char_model(b.wreck, char01) : b.wreck.blocks,
                     wreck_pose(b.heading_deg), 2 * b.wreck_half_w, 2 * b.wreck_half_h,
                     static_cast<float>(b.wreck_half_w), static_cast<float>(b.wreck_half_h));
    paste_pixels(out, wreck.pixels, wreck.w, wreck.h, b.wreck_x, b.wreck_y);
    return out;
}

} // namespace wof
