#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/blast_model.hpp"
#include "core/bomb_flight.hpp"
#include "core/crash_model.hpp"
#include "core/flak_listen.hpp"
#include "core/flak_model.hpp"
#include "core/gun_listen.hpp"
#include "core/gun_voice.hpp"
#include "core/mixer.hpp"
#include "core/sound_space.hpp"
#include "core/world.hpp"
#include "game/sheet_engines.hpp"

namespace wof::game {

// What the bombs' sheet (game/blast_sheet), the crashes' (game/crash_sound_sheet) and the flak's
// (game/flak_sheet) render with: a little flight (core/bomb_flight) heard as the game hears it
// (core/blast_listen) and mixed by its mixer.

using Samples = std::vector<std::int16_t>;

inline constexpr int kRate = kSampleRate;
inline constexpr int kTick = kGunTickSamples;
inline constexpr int kSecond = kTicksPerSecond;
inline constexpr float kFeetPerU = BombFlight::kFeetPerU;
inline constexpr float kCruise = BombFlight::kCruise;

[[nodiscard]] std::string mode_word(HearMode m); // "ARCADE", "SIMULATION"
[[nodiscard]] std::string suffix(HearMode m);    // "", "-sim"
inline constexpr std::array<HearMode, 2> kModes{HearMode::Arcade, HearMode::Simulation};

[[nodiscard]] inline std::size_t samples_at(double seconds) noexcept {
    return static_cast<std::size_t>(seconds * kRate);
}

// What every render plays from: the blasts, the crashes, the flak, the rush, a Hurricane I's
// Brownings and its engine.
struct Kit {
    BlastTables blasts;
    CrashTables crashes;
    FlakTables flak;
    Samples rush; // empty: its recipe is missing, bad or a loop
    GunTableSet guns;
    std::unique_ptr<Engines> engines;
    Rules rules;
};
[[nodiscard]] Kit make_kit(const std::string& base, const SoundParams& p);

// How a flight's mix is kept: each voice hard left, or placed as in flight (its left side); and
// through the final limiter, as the device plays it, or cut flat at full scale without it.
struct Take {
    bool placed = false;
    bool limited = false;
};

// A flight as main.cpp has it: each tick BlastListen takes its blasts and crashes and plans the
// voices, played here on the game's mixer.
class Flight {
  public:
    Flight(const Kit& kit, const SoundParams& p, HearMode mode, float height_u, float speed,
           Take take = {}, PlaneId you = PlaneId::Hurricane1)
        : kit_(kit), p_(p), mode_(mode), take_(take), mixer_(48, 8), flight_(height_u, speed, you) {
    }

    [[nodiscard]] BombFlight& bombs() noexcept { return flight_; }

    // Your engine, a Hurricane I's Merlin, at full throttle; and it stops, as it does in a crash.
    void engine();
    void stop_engine() { mixer_.stop(engine_); }
    // Your eight Brownings, firing on each tick that says so; and let go.
    void guns();
    void stop_guns() { mixer_.stop(guns_); }
    // Another Hurricane I `away` u off, its engine at full throttle and its Brownings firing on
    // every tick from here on.
    void another(float away);

    void tick(bool fire = false);
    // The battle held from here on, the effects as the game holds them (core/mixer.hpp,
    // EffectsHold): no more ticks of it, the sound going on.
    void hold(EffectsHold how);
    // Every blast and crash stopped, as leaving the battle does.
    void leave();
    void run_for(double seconds) {
        for (int t = 0; t < static_cast<int>(std::lround(seconds * kSecond)); ++t) {
            tick();
        }
    }
    // Each blast from here on in this variant, not the one the game would pick.
    void in_variant(int variant) noexcept { variant_ = variant; }
    // On until every bomb has burst and died away.
    void run_out() {
        while (!quiet()) {
            tick();
        }
    }

    [[nodiscard]] bool quiet() const noexcept {
        return listen_.waiting() == 0 && listen_.blasts_playing() == 0 &&
               !listen_.own_crash_playing() && flight_.world().bombs.empty() &&
               flight_.world().flak.shells.empty();
    }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return mixer_.limiter(); }
    // Flak bursts and light flak rounds heard so far.
    [[nodiscard]] int bursts() const noexcept { return bursts_; }
    [[nodiscard]] int flak_rounds() const noexcept { return flak_rounds_; }
    [[nodiscard]] int most() const noexcept { return most_; } // the highest sample, both sides
    [[nodiscard]] std::int64_t cut() const noexcept { return cut_; } // samples at full scale
    [[nodiscard]] Samples take() { return std::move(out_); }

  private:
    [[nodiscard]] VoiceParams placed(VoiceParams v) const noexcept {
        v.pan = take_.placed ? v.pan : -1.0f;
        return v;
    }
    void run(const BlastAction& a);
    void run_gun(const GunVoiceAction& a);
    void plan();
    void fire_rounds(VoiceId id, int held);

    const Kit& kit_;
    const SoundParams& p_;
    HearMode mode_;
    Take take_;
    Mixer mixer_;
    BombFlight flight_;
    BlastListen listen_;
    std::vector<BlastAction> actions_;
    std::array<VoiceId, kBlastSlots> voices_{};
    FlakGuns flak_;
    std::vector<GunVoiceAction> gun_actions_;
    std::array<VoiceId, kMaxFlakGuns> flak_voices_{};
    GunFit fit_;
    VoiceId engine_;
    VoiceId guns_;
    VoiceId others_;
    int held_ = 0;
    int others_held_ = 0;
    bool frozen_ = false; // held
    int variant_ = -1;
    int bursts_ = 0;
    int flak_rounds_ = 0;
    Samples out_;
    int most_ = 0;
    std::int64_t cut_ = 0;
};

// The loudest 125 ms of samples [from, to), dBFS: how loud a blast seems (a sound meter's "fast").
[[nodiscard]] double loudest_125(const Samples& s, std::size_t from, std::size_t to);

} // namespace wof::game
