#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <span>
#include <vector>

#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_model.hpp"
#include "core/gun_voice.hpp"
#include "core/mixer.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/sound_space.hpp"

namespace wof {

struct Rules; // core/world.hpp

// Your guns in flight (#408 build plan B; design/sound_guns.md, The events F1, and How it's heard):
// which rounds your plane's gun voice fires and how it's heard, worked out each frame from the
// world as the view shows it. Pure: the front end (game/gun_sounds) carries the plan out on Audio's
// gun voice. It reads the bodies and the fits, and never changes them. Others' guns and gunners are
// build plan C.
//
// - The rounds: each tick, each of your gun entries' GunState::fired difference is that slot's
//   budget (new_rounds: a drop, a respawn or a reconciliation, counts as nothing; a jump past what
//   the ticks between could fire is capped). Your fixed guns and your own gunner alike.
// - Heard only from your cockpit (ear_of: the view on your own plane, flying). ARCADE: the close
//   mix, own_guns loud, unmuffled. SIMULATION: each slot's cockpit mix by where it sits
//   (cockpit_mix), sim_own_guns loud, through your cockpit as your engine is (own_engine_muffle).
//   Your gunner, in both: the gunner mix, own_gunner of your guns' loudness, wherever that's set.
// - The voice starts on the first rounds, kept (PlayOptions::keep: never dropped for another), and
//   stops kGunStopTicks after the last; a change of plane, fit or Sound Mode stops it, the next
//   rounds starting it afresh. With the Guns volume at 0 none starts (design/sound_guns.md, Type
//   volumes in the drop order).

// A plane's guns as its gun voice plays them: each GunSpec entry a slot, its gun type, real guns,
// one gun's rate (GunSpec::rpm / barrels, rounded), its cockpit mix and whether it's a gunner's.
struct GunFitSlot {
    GunType type = GunType::Browning303;
    int guns = 1;
    std::int32_t rpm = 0;
    GunMix cockpit = GunMix::Wing;
    bool gunner = false;

    friend constexpr bool operator==(const GunFitSlot&, const GunFitSlot&) = default;
};
struct GunFit {
    int count = 0;
    std::array<GunFitSlot, kMaxGunSlots> slot{};

    friend constexpr bool operator==(const GunFit&, const GunFit&) = default;
};

// Where a gun sits, as the cockpit hears it (design/sound_guns.md, The calibre's weight): a fixed
// gun within kCowlU of the middle is a cowl, hub or nose gun (a twin's nose guns too); a fixed gun
// further out is a wing gun; a gunner's (nose, dorsal or ventral mount), the gunner's.
inline constexpr float kCowlU = 1.5f;
[[nodiscard]] GunMix cockpit_mix(const GunSpec& g) noexcept;
// One real gun's rate: the entry's over its guns, to the nearest round a minute.
[[nodiscard]] std::int32_t one_gun_rpm(const GunSpec& g) noexcept;
[[nodiscard]] GunFit gun_fit_of(std::span<const GunSpec> guns) noexcept;
[[nodiscard]] GunFit gun_fit_of(const PlaneRules& p) noexcept;
[[nodiscard]] GunFit gun_fit_of(const PlaneType& t) noexcept;

// The gun sound's numbers from the tuning (sound.gun_*; design/sound_guns.md), with `lead` (the
// model's default, thump-led) for the tables.
[[nodiscard]] GunSoundParams gun_params_of(const SoundParams& p,
                                           GunLead lead = GunSoundParams{}.lead) noexcept;

// A gun type's tables at one gun's rate: one set the bank builds for each pair any plane flies with
// (decided 31: per type and rate).
struct GunTableKey {
    GunType type = GunType::Browning303;
    std::int32_t rpm = 0;

    friend constexpr auto operator<=>(const GunTableKey&, const GunTableKey&) = default;
};
// Every pair the game's planes fly with, every plane at every GUNS step with its gunners (bombers
// too: their gunners come back with them), and each gun type at its sheet rate (kGunSheetRpm, the
// sound board's), sorted and once each. Allocates: the loader's or the main thread's.
[[nodiscard]] std::vector<GunTableKey> gun_table_keys();
// The rate each gun type is heard at alone (the sound sheet's burst and the board's GUNS rows): its
// usual game rate in a wing or as fitted (design/sound_guns.md, The gun types: Game).
[[nodiscard]] std::int32_t gun_sheet_rpm(GunType t) noexcept;
// The best table set for a type and rate in `keys` (sorted): that pair, else the same type's
// nearest rate; -1 if the type has none.
[[nodiscard]] int find_gun_table(std::span<const GunTableKey> keys, GunType type,
                                 std::int32_t rpm) noexcept;
// A gun type's calibre, for its generic spec when it has none of its own (design/sound_guns.md,
// The gun spec files: rifle, heavy, cannon20 ...; core/gun_spec.hpp calibre_word).
[[nodiscard]] Calibre gun_type_calibre(GunType t) noexcept;

// Every gun's tables the game plays (decided 31: per type and rate), built at load (game/audio's
// SoundLibrary) and handed to the audio thread in a bank, never changed after.
struct GunTableSet {
    std::vector<GunTableKey> keys; // sorted (gun_table_keys)
    std::vector<GunTables> tables; // each key's; none (empty) where its type has no good spec
    GunSoundParams params;         // the lead and level spread they were built with
};
// The set for `keys` from each gun type's spec (`specs`, by GunType; null: none), at `p`'s lead
// and level spread. Allocates: the loader's or the main thread's (est. 50-100 ms in all).
[[nodiscard]] GunTableSet build_gun_table_set(std::span<const GunSoundSpec* const> specs,
                                              std::vector<GunTableKey> keys,
                                              const GunSoundParams& p);

// A slot's new rounds (F1): `now` - `before` (its GunState::fired), none for a drop, and at most
// what `ticks` ticks of an entry at `rpm` (its guns' together) could fire, as core/weapons.cpp
// fires them (more than one a tick past 3,600 a minute).
[[nodiscard]] int new_rounds(int before, int now, float rpm, int ticks) noexcept;

// How your own guns are heard (design/sound_guns.md, ARCADE and SIMULATION): centred, from the
// cockpit; own_guns in ARCADE, unmuffled; sim_own_guns in SIMULATION, through your cockpit
// (own_engine_muffle, as your engine is).
[[nodiscard]] VoiceParams own_guns_heard(HearMode mode, Cockpit cockpit,
                                         const SoundParams& p) noexcept;
// A fit's slots as the voice plays them in `mode`, their tables left for the front end to fill
// (GunSlotPlay::tables null): ARCADE's close mix for your fixed guns, SIMULATION's cockpit mixes;
// your gunner the gunner mix in both, at own_gunner, his share of your guns' loudness (the mode's
// gain, own_guns_heard, is the whole voice's).
[[nodiscard]] std::array<GunSlotPlay, kMaxGunSlots> own_slots(const GunFit& fit, HearMode mode,
                                                              const SoundParams& p) noexcept;

// Your gun voice stops this long after its last rounds (2 s and the longest table's tail).
inline constexpr int kGunStopTicks = 150;

// One change to your gun voice, for the front end to carry out (game/gun_sounds).
struct GunVoiceAction {
    enum class Kind : std::uint8_t {
        Start, // the voice for `fit` (its slots `slots`, their tables to fill), seeded by `seeds`,
               // heard as `params`, kept
        Fire,  // `rounds` more, each slot's
        Set,   // heard as `params`
        Stop,  // let go: no more shots, its last ring out
    };
    Kind kind = Kind::Start;
    GunFit fit;
    std::array<GunSlotPlay, kMaxGunSlots> slots{};
    std::array<std::uint32_t, kMaxGunSlots> seeds{};
    VoiceParams params;
    GunSoundParams gun;
    std::array<int, kMaxGunSlots> rounds{};
};

// The clocks the guns' rounds are counted on, in ticks: each gun's is the one its `fired` moves by
// (design/sound_guns.md, Multiplayer). In a game on this PC, and a host's, that's the world's tick
// for all. In a player's game, joined to a host's:
// - your plane flies on at once, a tick of its own each time (ClientSync::sequence), so its guns
//   never wait for the host's news;
// - your gunner's aim is the host's, so its rounds come with the snapshots, a few at once after a
//   late or lost one: the newest snapshot's tick (ClientSync::newest);
// - the others are shown where the host had them (World::tick, ClientSync::shown), which late
//   snapshots stand still and then move on two at a time.
struct GunClocks {
    std::uint32_t own = 0;    // your plane's guns
    std::uint32_t gunner = 0; // your own gunner
    std::uint32_t shown = 0;  // the others', as shown (for build plan C: nothing reads it yet)
    bool joined = false;      // a joined game's clocks, not the world's

    [[nodiscard]] static constexpr GunClocks world(std::uint32_t tick) noexcept {
        return {tick, tick, tick, false};
    }
    [[nodiscard]] static constexpr GunClocks client(std::uint32_t sequence, std::uint32_t newest,
                                                    std::uint32_t shown) noexcept {
        return {sequence, newest, shown, true};
    }
};

class GunListen {
  public:
    // This frame's changes, appended to `out`: `bodies` the world's as the view draws them,
    // `listener` your plane and the view's, `clocks` what the rounds are counted on, and whether
    // guns may start (`allowed`: the Guns volume over 0). A clock that starts again (a new battle)
    // or changes (a game joined or left) is a new count: the voice stops, and rounds fired before
    // it are never played, all at once or late.
    void plan(std::span<const Body> bodies, const Rules& rules, const Listener& listener,
              const SoundParams& p, const GunClocks& clocks, bool allowed,
              std::vector<GunVoiceAction>& out);
    // No flight (the title, the hangar): the voice stops, and the rounds are counted afresh.
    void stop_all(std::vector<GunVoiceAction>& out);
    // The voice is gone (the mixer's notice: refused or dropped): the next rounds start it again.
    void forget() noexcept { on_ = false; }

    [[nodiscard]] bool on() const noexcept { return on_; }

  private:
    bool on_ = false;
    bool seen_ = false; // `fired_` holds the counts at `clocks_`
    int body_ = -1;
    GunFit fit_;
    HearMode mode_ = HearMode::Arcade;
    std::array<int, kMaxGunSlots> fired_{};
    GunClocks clocks_;
    std::uint32_t last_rounds_ = 0; // by your plane's clock
    VoiceParams sent_;
};

} // namespace wof
