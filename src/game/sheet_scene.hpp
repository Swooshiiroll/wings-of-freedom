#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "core/blast_listen.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_listen.hpp"
#include "core/hit_listen.hpp"
#include "core/hit_model.hpp"
#include "core/mixer.hpp"
#include "core/sound_recipe.hpp"
#include "core/world.hpp"
#include "core/wound_listen.hpp"
#include "game/sheet_engines.hpp"
#include "game/sheet_flight.hpp"

namespace wof::game {

// What the scenes play from, beside the bombs' kit: the engines, the hits and the ringing.
struct SceneTables {
    Kit kit;
    Engines engines;
    HitTables hits;
    std::optional<Recipe> ringing;
};

// A little battle heard as main.cpp hears the game, tick by tick, by every planner of it, and mixed
// by its mixer through the final limiter (game/wound_sheet, balance_sheet).
class HeardScene {
  public:
    struct How {
        bool wounds = true; // your own wounds heard (off: as if you had none)
        // As it played before the balance (#455), to hear the two side by side: every voice as its
        // engine or its guns come out, the others as loud as you. (Not for a falling plane, whose
        // howl's hold is on the same trim.)
        bool before = false;
        std::uint32_t start = 0; // added to the seeds: another take of the same noise
        // From the camera as it first was with the balance: the plane it rides with at full
        // loudness, and the others at your own engine's level in SIMULATION too.
        bool camera_before = false;
        // What's outside as it was before the standard (#463): in SIMULATION at levels of its own,
        // as your engine and guns are; and hits on other planes louder, yours at one level from
        // any distance, never through the cockpit. (So it is in the two above.)
        bool outside_before = false;
    };
    HeardScene(const SceneTables& t, const SoundParams& p, HearMode mode, How how);
    HeardScene(const SceneTables& t, const SoundParams& p, HearMode mode)
        : HeardScene(t, p, mode, How{}) {}

    // One of the game's ticks: `w` just stepped, `before` its bodies a tick ago, `clock` its ticks.
    void tick(const World& w, const std::vector<Body>& before, const Rules& rules,
              const Listener& listener, std::uint32_t clock);

    [[nodiscard]] Samples take() { return std::move(out_); }
    // Both sides, interleaved, as the device is fed them.
    [[nodiscard]] const Samples& stereo() const noexcept { return stereo_; }
    [[nodiscard]] int most() const noexcept { return most_; }
    // Samples cut flat inside its engines, where no level after can show it.
    [[nodiscard]] std::int64_t cut() const noexcept { return cut_; }
    [[nodiscard]] int voices() const noexcept { return most_voices_; }
    [[nodiscard]] const FinalLimiter& limiter() const noexcept { return mixer_.limiter(); }

  private:
    void ring(float gain);
    [[nodiscard]] VoiceParams heard(VoiceParams v) const noexcept;
    [[nodiscard]] VoiceParams heard_from_camera(const EngineAction& a) const noexcept;
    [[nodiscard]] bool old_outside() const noexcept {
        return how_.outside_before || how_.before || how_.camera_before;
    }
    [[nodiscard]] float sim_over_arcade(float sim, float arcade) const noexcept;
    [[nodiscard]] VoiceParams hits_before(const HitStreamAction& a) const noexcept;
    void run(const EngineAction& a);
    void run(const GunVoiceAction& a);
    void run(const HitStreamAction& a);
    void run(const BlastAction& a);

    const SceneTables& t_;
    SoundParams p_;
    HearMode mode_;
    How how_;
    Mixer mixer_;
    WoundListen wounds_;
    EngineListen engine_;
    GunListen guns_;
    OtherGuns others_;
    HitListen hits_;
    BlastListen blasts_;
    std::vector<EngineAction> engine_out_;
    std::vector<GunVoiceAction> gun_out_;
    std::vector<HitStreamAction> hit_out_;
    std::vector<BlastAction> blast_out_;
    VoiceId ringing_;
    std::array<VoiceId, kEngineSlots> engine_voice_{};
    std::array<VoiceId, kGunVoicesHeard> gun_voice_{};
    std::array<VoiceId, kHitStreams> hit_voice_{};
    std::array<VoiceId, kBlastSlots> blast_voice_{};
    Samples out_;
    Samples stereo_;
    int most_ = 0;
    int most_voices_ = 0;
    std::int64_t cut_ = 0;
    bool camera_ = false; // this tick, on another's plane, and whose
    int eye_ = -1;
    bool eye_falls_ = false;
};

// The ends of a render faded over 20 ms: it starts and stops with an engine running.
void fade_ends(Samples& s);

} // namespace wof::game
