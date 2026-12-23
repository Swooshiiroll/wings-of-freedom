#include "core/flak_listen.hpp"

#include <algorithm>
#include <cstddef>

#include "core/flak_sound.hpp"
#include "core/iso.hpp"
#include "core/world.hpp"

namespace wof {

VoiceParams flak_gun_heard(float x, float y, const Ear& ear, const Listener& listener,
                           const SoundParams& p) noexcept {
    const SoundPoint from{x, y, 0.0f, 0.0f, 0.0f, 0.0f};
    const float away = heard_distance(from.x - ear.at.x, from.y - ear.at.y, from.z - ear.at.z, p);
    VoiceParams v = outside_shots_heard(p.flak_guns, away, listener.mode,
                                        ear.from == HearFrom::Cockpit, ear.outside, p);
    v.pan = sound_pan(listener.xf.at(x, y, 0.0f).x, listener.view_w, p);
    v.pitch = doppler_ratio(ear.at, from, p);
    return v;
}

int FlakGuns::playing() const noexcept {
    return static_cast<int>(std::count_if(voices_.begin(), voices_.end(),
                                          [](const Voice& v) { return v.on && !v.cut; }));
}

void FlakGuns::forget(int voice) noexcept {
    if (voice >= 0 && voice < kMaxFlakGuns) {
        voices_[static_cast<std::size_t>(voice)] = Voice{};
    }
}

void FlakGuns::dropped(int voice) noexcept {
    if (voice >= 0 && voice < kMaxFlakGuns) {
        Voice& v = voices_[static_cast<std::size_t>(voice)];
        v.cut = v.on;
    }
}

void FlakGuns::see(const GunClocks& clocks) noexcept {
    // A clock that starts again (a new battle) or changes (a game joined or left): afresh.
    if (started_ && (clocks_.joined != clocks.joined || clocks.own < clocks_.own ||
                     clocks.shown < clocks_.shown)) {
        afresh_ = true;
        collecting_ = false;
        rounds_.clear();
    }
    started_ = true;
    clocks_ = clocks;
}

void FlakGuns::collect(const World& world, const GunClocks& clocks) {
    see(clocks);
    ++now_;
    const std::vector<FlakGun>& guns = world.flak.guns;
    rounds_.resize(guns.size());
    const std::uint32_t passed = collecting_ ? clocks.shown - collected_ : 1;
    if (!clocks.joined) {
        for (std::size_t g = 0; g < guns.size(); ++g) {
            rounds_[g] += flak_fired(guns[g], passed) ? 1 : 0;
        }
    } else {
        // Whatever was fired from `through_` on is new; what's older than kGunJumpTicks isn't
        // played late, and nor is what was in the air as the game was joined.
        std::uint32_t through = collecting_ ? through_ : 0; // (another battle's ticks are no guide)
        for (const Round& r : world.rounds) {
            if (r.owner > -2 || (collecting_ && r.born < through_)) {
                continue;
            }
            through = std::max(through, r.born + 1);
            const std::int64_t gun = -2 - std::int64_t{r.owner};
            if (collecting_ && gun < static_cast<std::int64_t>(guns.size()) &&
                clocks.shown <= r.born + kGunJumpTicks) {
                ++rounds_[static_cast<std::size_t>(gun)];
            }
        }
        through_ = collecting_ ? through : std::max(through, clocks.shown);
    }
    collected_ = clocks.shown;
    collecting_ = true;
}

void FlakGuns::stop(std::size_t voice, std::vector<GunVoiceAction>& out) {
    Voice& v = voices_[voice];
    if (v.on && !v.cut) {
        GunVoiceAction a;
        a.kind = GunVoiceAction::Kind::Stop;
        a.voice = static_cast<int>(voice);
        a.body = v.gun;
        out.push_back(a);
    }
    v = Voice{};
}

void FlakGuns::stop_all(std::vector<GunVoiceAction>& out) {
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        stop(i, out);
    }
    rounds_.clear();
    started_ = false;
    afresh_ = false;
    collecting_ = false;
    came_back_ = false;
}

void FlakGuns::plan(std::span<const Body> drawn, const World& world, const GunClocks& clocks,
                    const Listener& listener, const SoundParams& p, bool allowed, int room,
                    bool engines_waiting, std::vector<GunVoiceAction>& out) {
    see(clocks);
    if (afresh_) {
        // (the new battle's first shots are kept)
        for (std::size_t i = 0; i < voices_.size(); ++i) {
            stop(i, out);
        }
        afresh_ = false;
    }
    const std::vector<FlakGun>& guns = world.flak.guns;
    rounds_.resize(guns.size());
    const Ear ear = ear_of(drawn, listener, p);
    allowed = allowed && ear.from != HearFrom::Nowhere;

    const auto voice_of = [this](int gun) -> Voice* {
        const auto it = std::find_if(voices_.begin(), voices_.end(),
                                     [gun](const Voice& v) { return v.on && v.gun == gun; });
        return it != voices_.end() ? &*it : nullptr;
    };
    // Those whose place another gun has taken.
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        const Voice& v = voices_[i];
        if (v.on && (static_cast<std::size_t>(v.gun) >= guns.size() ||
                     !(flak_gun_fit(guns[static_cast<std::size_t>(v.gun)].nation,
                                    guns[static_cast<std::size_t>(v.gun)].kind) == v.fit))) {
            stop(i, out);
        }
    }
    // The guns heard: those with new rounds, or with a voice and rounds not long ago.
    ranked_.clear();
    for (std::size_t g = 0; g < guns.size() && allowed; ++g) {
        if (guns[g].kind == FlakKind::Heavy) {
            continue;
        }
        Voice* v = voice_of(static_cast<int>(g));
        const bool fires = rounds_[g] > 0;
        if (v != nullptr && fires) {
            v->last = now_;
        }
        if (!fires &&
            (v == nullptr || now_ - v->last > static_cast<std::uint32_t>(kGunStopTicks))) {
            continue;
        }
        const float gain = distance_gain(
            heard_distance(guns[g].x - ear.at.x, guns[g].y - ear.at.y, -ear.at.z, p), p);
        if (gain <= 0.0f || (v == nullptr && gain < kStartGain)) {
            continue;
        }
        ranked_.push_back({static_cast<int>(g), v != nullptr ? gain * kKeepHeard : gain});
    }
    take_loudest(ranked_, std::clamp(p.flak_voices, 0, kMaxFlakGuns), heard_);
    for (std::size_t i = 0; i < voices_.size(); ++i) {
        if (voices_[i].on &&
            std::find(heard_.begin(), heard_.end(), voices_[i].gun) == heard_.end()) {
            stop(i, out);
        }
    }

    int left = room; // less those started here
    for (const int gun : heard_) {
        const FlakGun& g = guns[static_cast<std::size_t>(gun)];
        const int fired = rounds_[static_cast<std::size_t>(gun)];
        Voice* v = voice_of(gun);
        bool starts = v == nullptr;
        if (v != nullptr && v->cut) {
            // Dropped: back with its next rounds once there's room and no engine waits for it, the
            // nearest first (they come nearest first), one a tick.
            const bool again = v->back && now_ - v->back_at < kBackAgainTicks;
            if (fired == 0 || left <= 0 || engines_waiting || again ||
                (came_back_ && back_at_ == now_)) {
                continue;
            }
            came_back_ = true;
            back_at_ = now_;
            v->cut = false;
            v->back = true;
            v->back_at = now_;
            starts = true;
        }
        if (v == nullptr) {
            const auto free =
                std::find_if(voices_.begin(), voices_.end(), [](const Voice& f) { return !f.on; });
            if (free == voices_.end()) {
                continue;
            }
            *free = Voice{};
            free->on = true;
            free->gun = gun;
            free->fit = flak_gun_fit(g.nation, g.kind);
            free->last = now_;
            v = &*free;
        }
        GunVoiceAction a;
        a.voice = static_cast<int>(v - voices_.data());
        a.body = gun;
        a.params = flak_gun_heard(g.x, g.y, ear, listener, p);
        if (starts) {
            a.kind = GunVoiceAction::Kind::Start;
            a.fit = v->fit;
            a.slots = outside_slots(v->fit);
            // (a seed no plane's guns have: gun_seed by a flak round's owner)
            a.seeds[0] = gun_seed(-2 - gun, 0);
            a.gun = outside_gun_params(p);
            out.push_back(a);
            v->sent = a.params;
            --left;
        } else if (worth_sending(v->sent, a.params)) {
            a.kind = GunVoiceAction::Kind::Set;
            out.push_back(a);
            v->sent = a.params;
        }
        if (fired > 0) {
            GunVoiceAction f;
            f.kind = GunVoiceAction::Kind::Fire;
            f.voice = a.voice;
            f.body = gun;
            f.rounds[0] = fired;
            out.push_back(f);
        }
    }
    std::fill(rounds_.begin(), rounds_.end(), 0);
}

} // namespace wof
