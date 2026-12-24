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
    return g.synced || std::abs(g.side_u) <= kCowlU ? GunMix::Cowl : GunMix::Wing;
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
                                                const SoundParams& p, float trim) noexcept {
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    // Your gunner is a share of your guns: the mode's own gain (own_guns_heard) turns both down.
    const std::int32_t gunner = to_q16(std::clamp(p.own_gunner, 0.0f, 2.0f) / trim, 0.0f, 8.0f);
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
    VoiceParams heard = own_guns_heard(
        listener.mode, cockpit_of(static_cast<PlaneId>(std::min<int>(b.type, kPlaneTypes - 1))), p);
    heard.trim =
        gun_trim(body_guns(b, rules),
                 listener.mode == HearMode::Simulation ? GunHeard::Cockpit : GunHeard::Close, p);
    if (any && allowed) {
        if (!on_) {
            GunVoiceAction a;
            a.kind = GunVoiceAction::Kind::Start;
            a.body = listener.you;
            a.keep = true; // your guns are never dropped for another voice
            a.fit = fit;
            a.slots = own_slots(fit, listener.mode, p, heard.trim);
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

// ---- Everyone else's guns ----

void RoundCounts::clear() noexcept {
    fired_.clear();
    through_ = 0;
}

void RoundCounts::update(std::span<const Round> rounds, std::size_t bodies, int you,
                         std::uint32_t shown) {
    fired_.resize(bodies);
    // A snapshot's rounds come due together, every one fired since the last's and none before
    // (ClientSync::on_snapshot), so whatever was fired from `through_` on is new.
    std::uint32_t through = through_;
    for (const Round& r : rounds) {
        if (r.owner == you || r.born < through_) {
            continue;
        }
        through = std::max(through, r.born + 1);
        if (r.owner < 0 || static_cast<std::size_t>(r.owner) >= bodies || r.gun >= kMaxGunSlots ||
            shown > r.born + kGunJumpTicks) {
            continue; // flak's, or too old to play
        }
        ++fired_[static_cast<std::size_t>(r.owner)][r.gun];
    }
    through_ = through;
}

int RoundCounts::fired(int body, int slot) const noexcept {
    return body >= 0 && static_cast<std::size_t>(body) < fired_.size() && slot >= 0 &&
                   slot < kMaxGunSlots
               ? fired_[static_cast<std::size_t>(body)][static_cast<std::size_t>(slot)]
               : 0;
}

std::array<GunSlotPlay, kMaxGunSlots> outside_slots(const GunFit& fit, float trim) noexcept {
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    for (int s = 0; s < std::clamp(fit.count, 0, kMaxGunSlots); ++s) {
        const GunFitSlot& f = fit.slot[static_cast<std::size_t>(s)];
        GunSlotPlay& play = slots[static_cast<std::size_t>(s)];
        play.mix = GunMix::Outside;
        play.rpm = f.rpm;
        play.guns = f.guns;
        play.gain = f.gunner ? to_q16(1.0f / trim, 0.0f, 4.0f) : kUnity;
    }
    return slots;
}

GunSoundParams outside_gun_params(const SoundParams& p) noexcept {
    GunSoundParams g = gun_params_of(p);
    g.air = true;
    return g;
}

VoiceParams outside_guns_heard(float distance_u, HearMode mode, bool from_cockpit,
                               const Muffle& outside, const SoundParams& p) noexcept {
    return outside_shots_heard(p.other_guns, distance_u, mode, from_cockpit, outside, p);
}

VoiceParams outside_shots_heard(float share, float distance_u, HearMode mode, bool from_cockpit,
                                const Muffle& outside, const SoundParams& p) noexcept {
    VoiceParams v;
    const float yours = mode == HearMode::Simulation && from_cockpit ? p.sim_own_guns : p.own_guns;
    v.gain = std::clamp(share * yours, 0.0f, 2.0f) * distance_gain(distance_u, p) * outside.gain;
    v.muffle_hz = stack_muffles(air_muffle(distance_u, p), outside).hz;
    return v;
}

VoiceParams other_guns_heard(const Body& b, const Ear& ear, const Listener& listener,
                             const SoundParams& p) noexcept {
    const SoundPoint from = body_point(b, p);
    const float away = heard_distance(from.x - ear.at.x, from.y - ear.at.y, from.z - ear.at.z, p);
    VoiceParams v =
        outside_guns_heard(away, listener.mode, ear.from == HearFrom::Cockpit, ear.outside, p);
    v.pan = sound_pan(listener.xf.at(b.x, b.y, b.z).x, listener.view_w, p);
    v.pitch = doppler_ratio(ear.at, from, p);
    return v;
}

void OtherGuns::forget(int voice) noexcept {
    if (voice >= 1 && voice <= kMaxOtherGuns) {
        voices_[static_cast<std::size_t>(voice - 1)] = Voice{};
    }
}

void OtherGuns::dropped(int voice) noexcept {
    if (voice >= 1 && voice <= kMaxOtherGuns) {
        Voice& v = voices_[static_cast<std::size_t>(voice - 1)];
        v.cut = v.on;
    }
}

OtherGuns::Voice* OtherGuns::voice_of(int body) noexcept {
    const auto it = std::find_if(voices_.begin(), voices_.end(),
                                 [body](const Voice& v) { return v.on && v.body == body; });
    return it != voices_.end() ? &*it : nullptr;
}

void OtherGuns::stop_all(std::vector<GunVoiceAction>& out) {
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        Voice& v = voices_[i];
        if (v.on && !v.cut) {
            GunVoiceAction a;
            a.kind = GunVoiceAction::Kind::Stop;
            a.voice = static_cast<int>(i) + 1;
            a.body = v.body;
            out.push_back(a);
        }
        v = Voice{};
    }
    counts_.clear();
    shots_.clear();
    started_ = false;
    came_back_ = false;
}

void OtherGuns::count(const GunScene& scene, const Rules& rules, int you, bool from_cockpit,
                      const GunClocks& clocks) {
    counts_.resize(scene.bodies.size());
    if (clocks.joined) {
        shots_.update(scene.rounds, scene.bodies.size(), you, clocks.shown);
    }
    const GunClocks was = started_ ? clocks_ : clocks;
    for (std::size_t i = 0; i < counts_.size(); ++i) {
        Count& c = counts_[i];
        const Body& b = scene.bodies[i];
        const auto body = static_cast<int>(i);
        const bool yours = body == you;
        c.fires = false;
        c.rounds = {};
        // Your own from your cockpit are GunListen's; a plane that isn't flying fires nothing.
        if ((yours && from_cockpit) || b.outcome != Outcome::Flying) {
            c.seen = false;
            continue;
        }
        const PlaneRules& plane = plane_of(rules, b);
        const GunFit fit = gun_fit_of(plane);
        std::array<int, kMaxGunSlots> now{};
        for (int s = 0; s < fit.count; ++s) {
            const auto k = static_cast<std::size_t>(s);
            now[k] = clocks.joined && !yours ? shots_.fired(body, s) : b.loadout.guns[k].fired;
        }
        // First seen, or another plane or fit in its place: counted from now.
        if (!c.seen || c.type != b.type || !(c.fit == fit)) {
            c.seen = true;
            c.type = b.type;
            c.fit = fit;
            c.level = body_guns(b, rules);
            c.fired = now;
            continue;
        }
        for (int s = 0; s < fit.count; ++s) {
            const auto k = static_cast<std::size_t>(s);
            const std::uint32_t passed = !yours               ? clocks.shown - was.shown
                                         : fit.slot[k].gunner ? clocks.gunner - was.gunner
                                                              : clocks.own - was.own;
            if (passed == 0) {
                continue; // within the same tick: counted once it moves on
            }
            if (passed <= kGunJumpTicks) {
                // A joined game's come a snapshot's at once, none of them old (RoundCounts).
                const std::uint32_t over = clocks.joined && !yours ? kGunJumpTicks : passed;
                c.rounds[k] =
                    new_rounds(c.fired[k], now[k], plane.guns[k].rpm, static_cast<int>(over));
                c.fires = c.fires || c.rounds[k] > 0;
            }
            c.fired[k] = now[k];
        }
    }
    clocks_ = clocks;
    started_ = true;
}

void OtherGuns::plan(const GunScene& scene, const Rules& rules, const Listener& listener,
                     const SoundParams& p, const GunClocks& clocks, bool allowed, int room,
                     bool engines_waiting, std::vector<GunVoiceAction>& out) {
    // Where you hear from by the world as it stands (as your own guns have it), its place as the
    // view draws it.
    Ear ear = ear_of(scene.bodies, listener, p);
    if (ear.from == HearFrom::Nowhere) {
        stop_all(out);
        return;
    }
    const auto drawn = [&scene](int body) -> const Body& {
        const auto i = static_cast<std::size_t>(body);
        return i < scene.drawn.size() ? scene.drawn[i] : scene.bodies[i];
    };
    ear.at = body_point(drawn(listener.eye), p);
    // A clock that starts again (a new battle) or changes (a game joined or left): a new count.
    if (started_ && (clocks_.joined != clocks.joined || clocks.own < clocks_.own ||
                     clocks.gunner < clocks_.gunner || clocks.shown < clocks_.shown)) {
        stop_all(out);
    }
    count(scene, rules, listener.you, ear.from == HearFrom::Cockpit, clocks);

    // The firing planes heard: those with new rounds, or with a voice and rounds not long ago.
    ranked_.clear();
    for (std::size_t i = 0; i < counts_.size(); ++i) {
        const Count& c = counts_[i];
        if (!c.seen) {
            continue;
        }
        const auto body = static_cast<int>(i);
        Voice* v = voice_of(body);
        if (v != nullptr && !(v->fit == c.fit)) {
            continue; // another plane's now: let go below
        }
        if (c.fires && v != nullptr) {
            v->last = clocks.own;
        }
        const bool lately =
            v != nullptr && clocks.own - v->last <= static_cast<std::uint32_t>(kGunStopTicks);
        if (!c.fires && !lately) {
            continue;
        }
        const Body& b = drawn(body);
        const float gain =
            distance_gain(heard_distance(b.x - ear.at.x, b.y - ear.at.y, b.z - ear.at.z, p), p);
        if (gain <= 0.0f || (v == nullptr && gain < kStartGain)) {
            continue;
        }
        ranked_.push_back({body, v != nullptr ? gain * kKeepHeard : gain});
    }
    take_loudest(ranked_, allowed ? std::clamp(p.gun_voices, 0, kMaxOtherGuns) : 0, heard_);

    // Let go of the rest.
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        Voice& v = voices_[i];
        if (!v.on || std::find(heard_.begin(), heard_.end(), v.body) != heard_.end()) {
            continue;
        }
        if (!v.cut) {
            GunVoiceAction a;
            a.kind = GunVoiceAction::Kind::Stop;
            a.voice = static_cast<int>(i) + 1;
            a.body = v.body;
            out.push_back(a);
        }
        v = Voice{};
    }

    // The ceiling on them all together: each one firing, by how near it is (every fit is about as
    // loud as another).
    const auto ridden = [&](int body) {
        return ear.from == HearFrom::Camera && body == listener.eye;
    };
    crowd_.clear();
    for (const int body : heard_) {
        const Voice* v = voice_of(body);
        const bool firing = (v == nullptr || !v->cut) &&
                            (counts_[static_cast<std::size_t>(body)].fires ||
                             (v != nullptr && clocks.own - v->last <= kStillFiringTicks));
        CrowdOne one;
        if (!ridden(body)) {
            const float gain = sound_gain(ear.at, body_point(drawn(body), p), p);
            one.power = gain * gain;
            // (between bursts, or its voice dropped: its next rounds start where they should)
            one.silent = !firing;
        }
        crowd_.push_back(one);
    }
    crowd_ceiling(crowd_, p.gun_crowd_db);
    const bool cuts = eye_ != listener.eye || from_ != ear.from;
    eye_ = listener.eye;
    from_ = ear.from;

    // Start those newly firing, or back from being dropped, and set and feed the rest.
    int left = room; // less those started here
    for (std::size_t at = 0; at < heard_.size(); ++at) {
        const int body = heard_[at];
        const Count& c = counts_[static_cast<std::size_t>(body)];
        Voice* v = voice_of(body);
        bool starts = v == nullptr;
        if (v != nullptr && v->cut) {
            // Dropped: back with its next rounds once there's room and no engine waits for it, the
            // nearest first (they come loudest first), one a tick.
            const bool again = v->back && clocks.own - v->back_at < kBackAgainTicks;
            if (!c.fires || left <= 0 || engines_waiting || again ||
                (came_back_ && back_at_ == clocks.own)) {
                continue;
            }
            came_back_ = true;
            back_at_ = clocks.own;
            v->cut = false;
            v->back = true;
            v->back_at = clocks.own;
            starts = true;
        }
        if (v == nullptr) {
            v = &*std::find_if(voices_.begin(), voices_.end(),
                               [](const Voice& x) { return !x.on; });
            v->on = true;
            v->body = body;
            v->fit = c.fit;
            v->last = clocks.own;
        }
        VoiceParams heard = other_guns_heard(drawn(body), ear, listener, p);
        const float trim = gun_trim(c.level, GunHeard::Outside, p);
        const float to = 20.0f * std::log10(std::max(crowd_[at].gain, 0.001f));
        // At once as the view cuts, and while it's silent: there's nothing to hear it move.
        v->turned_db = starts || cuts || crowd_[at].silent
                           ? to
                           : glide_db(v->turned_db, to, clocks.own - v->turned_at, kGunsUpTicks);
        v->turned_at = clocks.own;
        heard.trim = trim * gain_of_db(v->turned_db);
        GunVoiceAction a;
        a.voice = static_cast<int>(v - voices_.data()) + 1;
        a.body = body;
        a.params = heard;
        if (starts) {
            --left;
            a.kind = GunVoiceAction::Kind::Start;
            a.fit = c.fit;
            a.slots = outside_slots(c.fit, trim);
            for (int s = 0; s < kMaxGunSlots; ++s) {
                a.seeds[static_cast<std::size_t>(s)] = gun_seed(body, s);
            }
            a.gun = outside_gun_params(p);
            out.push_back(a);
            v->sent = heard;
        } else if (worth_sending(v->sent, heard)) {
            a.kind = GunVoiceAction::Kind::Set;
            out.push_back(a);
            v->sent = heard;
        }
        if (c.fires) {
            GunVoiceAction f;
            f.kind = GunVoiceAction::Kind::Fire;
            f.voice = a.voice;
            f.body = body;
            f.rounds = c.rounds;
            out.push_back(f);
        }
    }
}

} // namespace wof
