#include "game/sheet_scene.hpp"

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "core/engine_model.hpp"
#include "core/sound_sheet.hpp"
#include "core/tuning.hpp"

namespace wof::game {

HeardScene::HeardScene(const SceneTables& t, const SoundParams& p, HearMode mode, How how)
    : t_(t), p_(p), mode_(mode), how_(how), mixer_(48, 8) {}

void HeardScene::tick(const World& w, const std::vector<Body>& before, const Rules& rules,
                      const Listener& listener, std::uint32_t clock) {
    const GunClocks clocks = GunClocks::world(clock);
    eye_ = listener.eye;
    camera_ = ear_of(w.bodies, listener, p_).from == HearFrom::Camera;
    eye_falls_ = eye_ >= 0 && w.bodies[static_cast<std::size_t>(eye_)].damage.going_down;
    const LookParams look;
    hits_.collect(w, rules, listener.you, listener.eye, clocks);
    blasts_.collect(w, before, clocks,
                    {listener.you,
                     rules.weapon.blast_radius_u,
                     look.wreck_steep_deg,
                     look.wreck_shallow_deg,
                     {}});
    const int room = 48 - mixer_.active();
    const WoundHearing now =
        how_.wounds ? wounds_.plan(w.bodies, listener, p_, clocks) : WoundHearing{};
    mixer_.set_hearing(now.ears);
    ring(now.ringing);
    const SoundParams p = how_.wounds ? wounds_.heard_with(p_, mode_) : p_;
    engine_out_.clear();
    engine_.plan(w.bodies, rules, listener, t_.engines.recipes, p, engine_out_,
                 RevsClocks::world(clock), RevsParams{}, room);
    for (const EngineAction& a : engine_out_) {
        run(a);
    }
    gun_out_.clear();
    guns_.plan(w.bodies, rules, listener, p, clocks, true, gun_out_);
    others_.plan(GunScene{w.bodies, w.bodies, w.rounds}, rules, listener, p, clocks, true, room,
                 false, gun_out_);
    for (const GunVoiceAction& a : gun_out_) {
        run(a);
    }
    hit_out_.clear();
    hits_.plan(w.bodies, listener, p, clocks, true, room, false, hit_out_);
    for (const HitStreamAction& a : hit_out_) {
        run(a);
    }
    blast_out_.clear();
    blasts_.plan(w.bodies, w.bombs, clocks, listener, p,
                 {rules.flight.gravity, rules.scale.u_per_mph, rules.weapon.blast_radius_u}, true,
                 room, false, blast_out_);
    for (const BlastAction& a : blast_out_) {
        run(a);
    }
    most_voices_ = std::max(most_voices_, mixer_.active());
    std::array<std::int16_t, 2 * kTick> stereo{};
    mixer_.play_out(stereo.data(), kTick);
    cut_ = std::max(cut_, mixer_.engines_cut());
    for (std::size_t i = 0; i < stereo.size(); i += 2) {
        most_ = std::max({most_, std::abs(static_cast<int>(stereo[i])),
                          std::abs(static_cast<int>(stereo[i + 1]))});
        // (mono: the two sides together, as loud as a sound in the middle is on each)
        out_.push_back(static_cast<std::int16_t>((stereo[i] + stereo[i + 1]) / 2));
    }
    stereo_.insert(stereo_.end(), stereo.begin(), stereo.end());
}

VoiceParams HeardScene::heard_from_camera(const EngineAction& a) const noexcept {
    VoiceParams v = a.params;
    if (how_.camera_before && camera_ && a.body != 0) {
        const float now = a.body == eye_ ? (eye_falls_ ? 1.0f : own_engine_gain(mode_, p_))
                                         : outside_engine_gain(p_);
        v.trim *= (a.body == eye_ ? 1.0f : own_engine_gain(mode_, p_)) / now;
    }
    return v;
}

// How much louder than ARCADE's the outside's level was before the standard: SIMULATION's own,
// from your cockpit.
float HeardScene::sim_over_arcade(float sim, float arcade) const noexcept {
    const bool louder = old_outside() && mode_ == HearMode::Simulation && !camera_;
    return louder && arcade > 0.0f ? sim / arcade : 1.0f;
}

VoiceParams HeardScene::hits_before(const HitStreamAction& a) const noexcept {
    VoiceParams v = a.params;
    if (!old_outside() || a.stream == kHitsOnYou) {
        return v;
    }
    const float guns = p_.own_guns * sim_over_arcade(p_.sim_own_guns, p_.own_guns);
    if (a.stream <= kMaxYourTargets) {
        v.gain = 1.0f * guns; // (sound.your_hits, format 72's)
        v.muffle_hz = p_.own_hits_hz;
        v.pitch = 1.0f;
    } else {
        v.gain *= 0.7f / p_.other_hits * guns / p_.own_guns; // (sound.other_hits)
    }
    return v;
}

VoiceParams HeardScene::heard(VoiceParams v) const noexcept {
    if (how_.before) {
        v.trim = 1.0f;
        v.engine.level = kUnity;
        v.model[0].level = kUnity;
        v.model[1].level = kUnity;
    }
    return v;
}

void HeardScene::ring(float gain) {
    VoiceParams heard;
    heard.gain = gain;
    if (gain <= 0.0f) {
        mixer_.stop(ringing_);
        ringing_ = VoiceId{};
    } else if (ringing_.valid()) {
        mixer_.set(ringing_, heard);
    } else if (t_.ringing) {
        PlayOptions how;
        how.kind = SoundKind::WindCues;
        how.ears = true;
        ringing_ = mixer_.play_continuous(*t_.ringing, heard, how);
    }
}

void HeardScene::run(const EngineAction& a) {
    VoiceParams params = heard(heard_from_camera(a));
    if (a.body != 0 && !how_.before) { // (before the balance they had no such level)
        params.trim *= sim_over_arcade(p_.sim_own_engine, p_.own_engine);
    }
    VoiceId& v = engine_voice_[static_cast<std::size_t>(a.slot)];
    if (a.kind == EngineAction::Kind::Set) {
        mixer_.set(v, params);
        return;
    }
    mixer_.stop(v);
    v = VoiceId{};
    const auto family = static_cast<std::size_t>(a.family);
    if (a.kind == EngineAction::Kind::Stop) {
        return;
    }
    PlayOptions how;
    how.seed = a.seed + how_.start;
    const std::array<std::uint32_t, 2> seeds{a.seeds[0] + how_.start, a.seeds[1] + how_.start};
    how.keep = a.keep;
    how.kind = SoundKind::Engines;
    if (a.model && t_.engines.specs[family]) {
        v = mixer_.play_engine(build_engine(*t_.engines.specs[family], a.row), a.row, a.engines,
                               seeds, params, how);
    } else if (!a.model && a.recipe >= 0) {
        v = mixer_.play_continuous(*t_.engines.recipes.recipe[static_cast<std::size_t>(a.recipe)],
                                   params, how);
    }
}

void HeardScene::run(const GunVoiceAction& a) {
    VoiceParams params = heard(a.params);
    if (a.voice != kOwnGuns) {
        params.gain *= sim_over_arcade(p_.sim_own_guns, p_.own_guns);
    }
    VoiceId& v = gun_voice_[static_cast<std::size_t>(a.voice)];
    switch (a.kind) {
    case GunVoiceAction::Kind::Start: {
        std::array<GunSlotPlay, kMaxGunSlots> slots = a.slots;
        for (int s = 0; s < a.fit.count; ++s) {
            const auto i = static_cast<std::size_t>(s);
            const int at = find_gun_table(t_.kit.guns.keys, a.fit.slot[i].type, a.fit.slot[i].rpm);
            slots[i].tables = at >= 0 ? &t_.kit.guns.tables[static_cast<std::size_t>(at)] : nullptr;
        }
        PlayOptions how;
        how.keep = a.keep;
        how.kind = SoundKind::Guns;
        v = mixer_.play_guns(slots, a.fit.count, a.seeds, a.gun, params, how);
        break;
    }
    case GunVoiceAction::Kind::Fire:
        mixer_.fire(v, a.rounds);
        break;
    case GunVoiceAction::Kind::Set:
        mixer_.set(v, params);
        break;
    case GunVoiceAction::Kind::Stop:
        mixer_.stop(v);
        break;
    }
}

void HeardScene::run(const HitStreamAction& a) {
    VoiceId& v = hit_voice_[static_cast<std::size_t>(a.stream)];
    const VoiceParams params = hits_before(a);
    switch (a.kind) {
    case HitStreamAction::Kind::Start: {
        PlayOptions how;
        how.keep = a.keep;
        how.kind = SoundKind::Guns;
        v = mixer_.play_hits(&t_.hits, a.gun, a.under, a.wide, params, how);
        break;
    }
    case HitStreamAction::Kind::Hits:
        for (int k = 0; k < a.count; ++k) {
            mixer_.hit(v, a.shots[static_cast<std::size_t>(k)]);
        }
        break;
    case HitStreamAction::Kind::Set:
        mixer_.set(v, params);
        break;
    case HitStreamAction::Kind::Stop:
        mixer_.stop(v);
        break;
    }
}

void HeardScene::run(const BlastAction& a) {
    VoiceId& v = blast_voice_[static_cast<std::size_t>(a.slot)];
    PlayOptions how;
    how.kind = SoundKind::Explosions;
    how.level = a.level;
    how.full = a.full;
    how.length = a.length;
    if (a.kind == BlastAction::Kind::Set) {
        mixer_.set(v, a.params);
    } else if (a.kind == BlastAction::Kind::Stop) {
        mixer_.stop(v);
    } else if (a.kind == BlastAction::Kind::Blast) {
        if (const BlastTables::Sound* s = t_.kit.blasts.find(a.size, a.variant)) {
            v = mixer_.play(t_.kit.blasts.at(*s), s->length, a.params, how);
        }
    } else if (a.kind == BlastAction::Kind::Burst || a.kind == BlastAction::Kind::Fire) {
        const FlakTables& flak = t_.kit.flak;
        if (const FlakTables::Sound* s = a.kind == BlastAction::Kind::Burst
                                             ? flak.burst(a.size, a.variant)
                                             : flak.fire(a.size, a.variant)) {
            v = mixer_.play(flak.at(*s), s->length, a.params, how);
        }
    } else if (a.kind == BlastAction::Kind::Crash) {
        how.keep = a.slot == kOwnCrashSlot;
        how.rings = how.keep;
        v = mixer_.play_crash(&t_.kit.crashes, a.plan, a.params, how);
    }
}

// The ends of a render faded over 20 ms: it starts and stops with an engine running.
void fade_ends(Samples& s) {
    const std::size_t n = std::min(s.size() / 2, samples_at(0.02));
    for (std::size_t i = 0; i < n; ++i) {
        const double share = static_cast<double>(i) / static_cast<double>(n);
        s[i] = static_cast<std::int16_t>(s[i] * share);
        std::int16_t& last = s[s.size() - 1 - i];
        last = static_cast<std::int16_t>(last * share);
    }
}

} // namespace wof::game
