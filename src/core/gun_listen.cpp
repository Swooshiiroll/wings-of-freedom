#include "core/gun_listen.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <utility>

#include "core/engine_sound.hpp"
#include "core/fit_data.hpp"
#include "core/upgrades.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

std::int32_t to_q16(float v, float lo, float hi) noexcept {
    return static_cast<std::int32_t>(std::lround(std::clamp(v, lo, hi) * 65536.0f));
}

std::int32_t to_int(float v, float lo, float hi) noexcept {
    return static_cast<std::int32_t>(std::lround(std::clamp(v, lo, hi)));
}

} // namespace

GunMix cockpit_mix(const GunSpec& g) noexcept {
    if (g.mount != Mount::Fixed) {
        return GunMix::Gunner;
    }
    return std::abs(g.side_u) <= kCowlU ? GunMix::Cowl : GunMix::Wing;
}

std::int32_t one_gun_rpm(const GunSpec& g) noexcept {
    return static_cast<std::int32_t>(
        std::lround(std::max(0.0f, g.rpm) / static_cast<float>(std::max(1, g.barrels))));
}

GunFit gun_fit_of(std::span<const GunSpec> guns) noexcept {
    GunFit f;
    for (const GunSpec& g : guns) {
        if (f.count == kMaxGunSlots) {
            break;
        }
        f.slot[static_cast<std::size_t>(f.count++)] = {
            g.type, std::clamp(g.barrels, 1, kMaxGunsPerSlot), one_gun_rpm(g), cockpit_mix(g),
            g.mount != Mount::Fixed};
    }
    return f;
}

GunFit gun_fit_of(const PlaneRules& p) noexcept {
    return gun_fit_of(std::span<const GunSpec>(
        p.guns.data(), static_cast<std::size_t>(std::clamp(p.gun_count, 0, kMaxGuns))));
}

GunFit gun_fit_of(const PlaneType& t) noexcept {
    return gun_fit_of(std::span<const GunSpec>(
        t.guns.data(), static_cast<std::size_t>(std::clamp(t.gun_count, 0, kMaxGuns))));
}

GunSoundParams gun_params_of(const SoundParams& p, GunLead lead) noexcept {
    GunSoundParams g;
    g.lead = lead;
    g.level_spread = to_q16(p.gun_level_spread, 0.0f, 2.0f);
    g.detune = to_q16(p.gun_detune, 0.0f, 0.25f);
    g.start_ms = to_int(p.gun_start_ms, 0.0f, 500.0f);
    g.drive_cdb = to_int(p.gun_drive_db * 100.0f, -2400.0f, 2400.0f);
    g.ceiling_cdb = to_int(p.gun_ceiling_db * 100.0f, -2400.0f, 0.0f);
    g.attack_us = to_int(p.gun_attack_ms * 1000.0f, 0.0f, 5000.0f);
    g.release_ms = to_int(p.gun_release_ms, 1.0f, 2000.0f);
    g.body = true;
    return g;
}

std::int32_t gun_sheet_rpm(GunType t) noexcept {
    switch (t) {
    case GunType::Browning303:
        return 1150;
    case GunType::Vickers303:
        return 850;
    case GunType::Lewis303:
        return 800;
    case GunType::VickersK:
        return 950;
    case GunType::Browning30:
        return 1200;
    case GunType::Browning50:
        return 800;
    case GunType::Mg17:
        return 1200;
    case GunType::Mg15:
        return 1000;
    case GunType::Mg81:
        return 1500;
    case GunType::Mg131:
        return 750;
    case GunType::MgFf:
        return 520;
    case GunType::Mg151_20:
        return 700;
    case GunType::HispanoII:
        return 650;
    case GunType::HispanoV:
        return 750;
    case GunType::AnM2_20:
        return 650;
    case GunType::Madsen23:
        return 400;
    case GunType::Mk108:
        return 650;
    case GunType::Mk101:
        return 245;
    case GunType::Bk37:
        return 160;
    case GunType::VickersS:
        return 100;
    case GunType::Molins57:
        return 55;
    case GunType::M61a2:
        return 6000;
    case GunType::Type89:
        return 850;
    case GunType::Ho103:
        return 900;
    case GunType::Type3_13:
        return 800;
    case GunType::Type99_2:
        return 480;
    case GunType::Ho5:
        return 750;
    case GunType::Ho3:
        return 400;
    }
    return 1000;
}

std::vector<GunTableKey> gun_table_keys() {
    std::vector<GunTableKey> keys;
    for (int t = 0; t < kGunTypes; ++t) {
        const auto type = static_cast<GunType>(t);
        keys.push_back({type, gun_sheet_rpm(type)});
    }
    for (int i = 0; i < kPlaneTypes; ++i) {
        const auto plane = static_cast<PlaneId>(i);
        const int steps = std::max(1, ladder_steps(plane, FitPart::Guns));
        for (int s = 0; s < steps; ++s) {
            // fitted_type keeps a gunner's guns (fit_plane takes them off until the part's fitted).
            const GunFit fit = gun_fit_of(fitted_type(plane, outfit_with(FitPart::Guns, s)));
            for (int g = 0; g < fit.count; ++g) {
                const GunFitSlot& slot = fit.slot[static_cast<std::size_t>(g)];
                if (slot.rpm > 0) {
                    keys.push_back({slot.type, slot.rpm});
                }
            }
        }
    }
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end()), keys.end());
    return keys;
}

int find_gun_table(std::span<const GunTableKey> keys, GunType type, std::int32_t rpm) noexcept {
    const GunTableKey want{type, rpm};
    const auto it = std::lower_bound(keys.begin(), keys.end(), want);
    if (it != keys.end() && *it == want) {
        return static_cast<int>(it - keys.begin());
    }
    int best = -1;
    std::int32_t off = 0;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (keys[i].type != type) {
            continue;
        }
        const std::int32_t d = std::abs(keys[i].rpm - rpm);
        if (best < 0 || d < off) {
            best = static_cast<int>(i);
            off = d;
        }
    }
    return best;
}

Calibre gun_type_calibre(GunType t) noexcept {
    switch (t) {
    case GunType::Browning303:
    case GunType::Vickers303:
    case GunType::Lewis303:
    case GunType::VickersK:
    case GunType::Browning30:
    case GunType::Mg17:
    case GunType::Mg15:
    case GunType::Mg81:
    case GunType::Type89:
        return Calibre::Rifle;
    case GunType::Browning50:
    case GunType::Mg131:
    case GunType::Ho103:
    case GunType::Type3_13:
        return Calibre::Heavy;
    case GunType::MgFf:
    case GunType::Mg151_20:
    case GunType::HispanoII:
    case GunType::HispanoV:
    case GunType::AnM2_20:
    case GunType::M61a2:
    case GunType::Type99_2:
    case GunType::Ho5:
    case GunType::Ho3:
        return Calibre::Cannon20;
    case GunType::Madsen23:
        return Calibre::Cannon23;
    case GunType::Mk108:
        return Calibre::Cannon30;
    case GunType::Mk101:
        return Calibre::Cannon30L;
    case GunType::Bk37:
        return Calibre::Cannon37;
    case GunType::VickersS:
        return Calibre::Cannon40;
    case GunType::Molins57:
        return Calibre::Cannon57;
    }
    return Calibre::Rifle;
}

GunTableSet build_gun_table_set(std::span<const GunSoundSpec* const> specs,
                                std::vector<GunTableKey> keys, const GunSoundParams& p) {
    GunTableSet set;
    set.keys = std::move(keys);
    set.params = p;
    set.tables.reserve(set.keys.size());
    for (const GunTableKey& k : set.keys) {
        const auto t = static_cast<std::size_t>(k.type);
        const GunSoundSpec* spec = t < specs.size() ? specs[t] : nullptr;
        set.tables.push_back(
            spec != nullptr ? build_gun_tables(*spec, gun_type_id(k.type), k.rpm, p) : GunTables{});
    }
    return set;
}

int new_rounds(int before, int now, float rpm, int ticks) noexcept {
    if (now <= before || ticks <= 0) {
        return 0;
    }
    // The most a tick fires: core/weapons.cpp fires while a tick's 1/60 s has run the wait out.
    const auto per_tick = static_cast<int>(std::ceil(std::max(0.0f, rpm) / 3600.0f));
    const std::int64_t cap = std::int64_t{ticks} * std::max(1, per_tick) + 1;
    // (in 64 bits: a host's counts can be anything)
    return static_cast<int>(std::min(std::int64_t{now} - before, cap));
}

VoiceParams own_guns_heard(HearMode mode, Cockpit cockpit, const SoundParams& p) noexcept {
    VoiceParams v;
    v.gain = std::clamp(mode == HearMode::Simulation ? p.sim_own_guns : p.own_guns, 0.0f, 2.0f);
    v.muffle_hz = own_engine_muffle(mode, cockpit, p).hz;
    return v;
}

std::array<GunSlotPlay, kMaxGunSlots> own_slots(const GunFit& fit, HearMode mode,
                                                const SoundParams& p) noexcept {
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    // Your gunner is a share of your guns: the mode's own gain (own_guns_heard) turns both down.
    const std::int32_t gunner = to_q16(p.own_gunner, 0.0f, 2.0f);
    for (int s = 0; s < std::clamp(fit.count, 0, kMaxGunSlots); ++s) {
        const GunFitSlot& f = fit.slot[static_cast<std::size_t>(s)];
        GunSlotPlay& play = slots[static_cast<std::size_t>(s)];
        play.mix = f.gunner                       ? GunMix::Gunner
                   : mode == HearMode::Simulation ? f.cockpit
                                                  : GunMix::Close;
        play.rpm = f.rpm;
        play.guns = f.guns;
        play.gain = f.gunner ? gunner : kUnity;
    }
    return slots;
}

void GunListen::stop_all(std::vector<GunVoiceAction>& out) {
    if (on_) {
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Stop;
        out.push_back(a);
    }
    on_ = false;
    seen_ = false;
}

void GunListen::plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
                     const SoundParams& p, const GunClocks& clocks, bool allowed,
                     std::vector<GunVoiceAction>& out) {
    const Ear ear = ear_of(bodies, listener, p);
    const auto count = static_cast<int>(bodies.size());
    if (ear.from != HearFrom::Cockpit || listener.you < 0 || listener.you >= count) {
        stop_all(out); // not in your cockpit: your guns are silent, counted afresh after
        return;
    }
    const Body& b = bodies[static_cast<std::size_t>(listener.you)];
    const PlaneRules& plane = plane_of(rules, b);
    const GunFit fit = gun_fit_of(plane);
    std::array<int, kMaxGunSlots> now{};
    for (int s = 0; s < fit.count; ++s) {
        now[static_cast<std::size_t>(s)] = b.loadout.guns[static_cast<std::size_t>(s)].fired;
    }
    // Another plane, another fit, another clock (or the same started again) or another Sound Mode:
    // the voice stops (the next rounds start it afresh), and a new plane's or clock's rounds count
    // from now.
    const bool other = body_ != listener.you || !(fit == fit_) || clocks_.joined != clocks.joined ||
                       clocks.own < clocks_.own || clocks.gunner < clocks_.gunner;
    if (on_ && (other || mode_ != listener.mode)) {
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Stop;
        out.push_back(a);
        on_ = false;
    }
    if (!seen_ || other) {
        fired_ = now;
        clocks_ = clocks;
        seen_ = true;
    }
    body_ = listener.you;
    fit_ = fit;
    mode_ = listener.mode;

    // Each slot's rounds since its clock last moved: your guns' by your plane's, your gunner's by
    // its own.
    std::array<int, kMaxGunSlots> rounds{};
    bool any = false;
    for (int s = 0; s < fit.count; ++s) {
        const auto i = static_cast<std::size_t>(s);
        const std::uint32_t passed =
            fit.slot[i].gunner ? clocks.gunner - clocks_.gunner : clocks.own - clocks_.own;
        if (passed == 0) {
            continue; // within the same tick: counted once it moves on
        }
        rounds[i] = new_rounds(fired_[i], now[i], plane.guns[i].rpm,
                               static_cast<int>(std::min<std::uint32_t>(passed, 600)));
        fired_[i] = now[i];
        any = any || rounds[i] > 0;
    }
    clocks_ = clocks;
    const VoiceParams heard = own_guns_heard(
        listener.mode, cockpit_of(static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1))), p);
    if (any && allowed) {
        if (!on_) {
            GunVoiceAction a;
            a.kind = GunVoiceAction::Kind::Start;
            a.fit = fit;
            a.slots = own_slots(fit, listener.mode, p);
            for (int s = 0; s < kMaxGunSlots; ++s) {
                a.seeds[static_cast<std::size_t>(s)] = gun_seed(listener.you, s);
            }
            a.params = heard;
            a.gun = gun_params_of(p);
            out.push_back(a);
            on_ = true;
            sent_ = heard;
        }
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Fire;
        a.rounds = rounds;
        out.push_back(a);
        last_rounds_ = clocks.own;
    }
    if (on_ &&
        (!allowed || clocks.own - last_rounds_ > static_cast<std::uint32_t>(kGunStopTicks))) {
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Stop;
        out.push_back(a);
        on_ = false;
        return;
    }
    if (on_ && worth_sending(sent_, heard)) {
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Set;
        a.params = heard;
        out.push_back(a);
        sent_ = heard;
    }
}

} // namespace wof
