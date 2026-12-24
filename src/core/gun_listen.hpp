#pragma once

#include <array>
#include <compare>
#include <cstdint>
#include <span>
#include <vector>

#include "core/balance.hpp"
#include "core/body.hpp"
#include "core/engine_listen.hpp"
#include "core/gun_model.hpp"
#include "core/gun_voice.hpp"
#include "core/mixer.hpp"
#include "core/plane_rules.hpp"
#include "core/planes.hpp"
#include "core/sound_space.hpp"
#include "core/weapons.hpp"

namespace wof {

struct Rules; // core/world.hpp

// The guns in flight (#408 build plans B and C; design/sound_guns.md, The events F1, and How it's
// heard): which rounds each plane's gun voice fires and how it's heard, worked out each frame from
// the world as the view shows it. Pure: the front end (game/gun_sounds) carries the plan out on
// Audio's gun voices. It reads the bodies, the rounds and the fits, and never changes them.
//
// Yours (GunListen), one voice, kept:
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
//
// Everyone else's (OtherGuns), fighters, bombers and their gunners, teammates and bots, one voice a
// plane for all its guns:
// - The rounds: as yours, on the tick shown. A plane counts from when it's first seen flying, so
//   nothing it fired before is played; the same for a body that becomes another plane or fit, for
//   a battle begun afresh, and after a jump of the clock (kGunJumpTicks). In a joined game the
//   host's news of the others has no counts, so they're made from its rounds (RoundCounts).
// - Heard from outside (other_guns_heard): the outside mix, a share of your guns' loudness
//   (other_guns), by distance, pan and Doppler as an engine is, dulled by the air (air_muffle) and
//   your cockpit (Ear::outside). Its barrels keep their own clocks at any distance (decided 46).
//   From the camera, every plane that fires, yours and the one the view follows too, in open air.
// - The nearest gun_voices firing planes are heard, as the engines are chosen (kKeepHeard,
//   kStartGain). A voice starts on a plane's first rounds and stops kGunStopTicks after its last,
//   or once it's out of range or out-ranked.
// - One the mixer drops or refuses stays silent until there's room and no engine waits for it, then
//   starts again with its next rounds, the nearest first, one a tick (design/sound_guns.md, The
//   voice limit, A way back).
//
// Both are balanced (#455, core/balance.hpp; design/sound.md, Balance), on the voices' trims: every
// plane's fit within gun_range_db of the others, the heavier a little louder and the Hurricane I's
// eight Brownings as they are; and all the others firing at once never more than gun_crowd_db over
// one close by. Yours are never turned down for them, nor the guns of the plane the camera rides
// with.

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
// gun within kCowlU of the middle is a cowl, hub or nose gun (a twin's nose guns too), and so is a
// synchronised one wherever it is (decided 42: it fires through the propeller, right ahead); a
// fixed gun further out is a wing gun; a gunner's (nose, dorsal or ventral mount), the gunner's.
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
// gain, own_guns_heard, is the whole voice's). `trim` is what your fixed guns' balance turns that
// voice to (#455, gun_trim): your gunner's own level is kept under it.
[[nodiscard]] std::array<GunSlotPlay, kMaxGunSlots>
own_slots(const GunFit& fit, HearMode mode, const SoundParams& p, float trim = 1.0f) noexcept;

// A gun voice stops this long after its last rounds (2 s and the longest table's tail).
inline constexpr int kGunStopTicks = 150;

// The most other planes' guns heard at once (SoundParams::gun_voices is kept within it), and the
// voices with your own, which is the first (kOwnGuns).
inline constexpr int kMaxOtherGuns = 16;
inline constexpr int kGunVoicesHeard = kMaxOtherGuns + 1;
inline constexpr int kOwnGuns = 0;
static_assert(kGunVoicesHeard < kGunVoices, "the mixer has a gun voice for every one heard");

// One change to a gun voice, for the front end to carry out (game/gun_sounds).
struct GunVoiceAction {
    enum class Kind : std::uint8_t {
        Start, // the voice for `fit` (its slots `slots`, their tables to fill), seeded by `seeds`,
               // heard as `params`, with the voice's numbers `gun`; `keep`: never dropped
        Fire,  // `rounds` more, each slot's
        Set,   // heard as `params`
        Stop,  // let go: no more shots, its last ring out
    };
    Kind kind = Kind::Start;
    int voice = kOwnGuns; // which: yours, or another plane's (1 to kMaxOtherGuns)
    int body = -1;        // whose guns
    bool keep = false;    // Start: yours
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
    std::uint32_t shown = 0;  // the others', as shown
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

// ---- Everyone else's guns (build plan C) ----

// The clock shown further on than this between two frames (0.2 s) is a new count for the others:
// what was fired meanwhile is let go, never played all at once. Late snapshots catch up two ticks
// at a time (core/net_play.hpp, ClientSync), so only a long gap jumps so far.
inline constexpr std::uint32_t kGunJumpTicks = 12;

// The world this frame, as the others' guns read it.
struct GunScene {
    std::span<const Body> bodies;  // every plane as it stands: what it has fired, and its fit
    std::span<const Body> drawn;   // the same, where the view draws each (as its engine is heard)
    std::span<const Round> rounds; // the rounds in the air (a joined game's: RoundCounts)
};

// What the others have fired in a joined game. A host's snapshot brings your own plane whole, but
// no other's guns (core/net_sync.hpp, OtherBody: their GunState::fired stays 0). It brings their
// rounds, each once, with whose it is, from which gun slot, and the tick it was fired
// (Round::owner, gun and born): so they're counted here as they come due, as `fired` would have it.
// Never seen, here or on the screen: one that hit something before the snapshot it would have come
// in (within about two ticks: at point-blank range), and one whose two snapshots (the host sends
// each round twice) were both lost.
class RoundCounts {
  public:
    // The rounds that have come due since the last call, by the tick `shown`: each body's (of
    // `bodies`), but your own plane's (`you`: its guns' and its gunner's are in its own counts),
    // and none fired more than kGunJumpTicks before.
    void update(std::span<const Round> rounds, std::size_t bodies, int you, std::uint32_t shown);
    [[nodiscard]] int fired(int body, int slot) const noexcept;
    void clear() noexcept;

  private:
    std::vector<std::array<int, kMaxGunSlots>> fired_; // by body
    std::uint32_t through_ = 0;                        // rounds fired before this tick are counted
};

// A fit's slots as another plane's voice plays them: every gun, its gunners' too, in the outside
// mix at full level (its gunners' under its voice's `trim`, as own_slots), their tables left for
// the front end to fill.
[[nodiscard]] std::array<GunSlotPlay, kMaxGunSlots> outside_slots(const GunFit& fit,
                                                                  float trim = 1.0f) noexcept;
// A plane whose last rounds are longer ago than this (0.5 s) isn't firing, for the others' ceiling.
inline constexpr std::uint32_t kStillFiringTicks = 30;
// The voice's numbers for it: yours (gun_params_of), over the air instead of your airframe.
[[nodiscard]] GunSoundParams outside_gun_params(const SoundParams& p) noexcept;
// How guns outside your plane are heard from `distance_u` away (heard_distance), but for their pan
// and Doppler: other_guns of your guns' loudness (sim_own_guns from your cockpit in SIMULATION,
// else own_guns), by the distance (distance_gain), through the air (air_muffle) and `outside`
// (Ear::outside).
[[nodiscard]] VoiceParams outside_guns_heard(float distance_u, HearMode mode, bool from_cockpit,
                                             const Muffle& outside, const SoundParams& p) noexcept;
// The same for any shots or hits outside your plane at `share` of your guns' loudness (other_guns;
// other_hits, core/hit_listen.hpp).
[[nodiscard]] VoiceParams outside_shots_heard(float share, float distance_u, HearMode mode,
                                              bool from_cockpit, const Muffle& outside,
                                              const SoundParams& p) noexcept;
// Another plane's, `b` as the view draws it, from `ear`: with its pan by its place on the view and
// its Doppler. The plane the camera rides with is at full loudness, with none.
[[nodiscard]] VoiceParams other_guns_heard(const Body& b, const Ear& ear, const Listener& listener,
                                           const SoundParams& p) noexcept;

class OtherGuns {
  public:
    struct Voice {
        bool on = false;
        int body = -1;
        GunFit fit;
        VoiceParams sent;
        std::uint32_t last = 0; // its last rounds, by your own clock
        bool cut = false;       // gone (dropped): silent, waiting for room
        bool back = false;      // it has come back from that, last at `back_at`
        std::uint32_t back_at = 0;
        float turned_db = 0.0f; // the others' ceiling, gliding, last by `turned_at` (your clock)
        std::uint32_t turned_at = 0;
    };

    // This frame's changes, appended to `out`: `scene` the world, `clocks` what the rounds are
    // counted on, whether guns may start (`allowed`: the Guns volume over 0), the mixer's free
    // voices (`room`, Audio::room) and whether an engine waits for one (EngineListen::waiting).
    void plan(const GunScene& scene, const Rules& rules, const Listener& listener,
              const SoundParams& p, const GunClocks& clocks, bool allowed, int room,
              bool engines_waiting, std::vector<GunVoiceAction>& out);
    // No flight (the title, the hangar): every voice stops, and every plane is counted afresh.
    void stop_all(std::vector<GunVoiceAction>& out);
    // A Start the front end couldn't carry out: `voice` is let go, its plane's next rounds trying
    // again.
    void forget(int voice) noexcept;
    // `voice` is gone, by the audio thread's notice (dropped for another, or refused as it
    // started): silent until there's room, or its plane has stopped firing (kGunStopTicks) and
    // fires afresh. None comes back twice within kBackAgainTicks.
    void dropped(int voice) noexcept;

    // Each voice, 1 to kMaxOtherGuns in order.
    [[nodiscard]] std::span<const Voice> voices() const noexcept { return voices_; }

  private:
    // A plane's guns as last counted.
    struct Count {
        bool seen = false; // `fired` holds its count at `clocks_`
        bool fires = false;
        std::uint8_t type = 0;
        GunFit fit;
        const GunLevel* level = nullptr; // its fixed guns' (body_guns)
        std::array<int, kMaxGunSlots> fired{};
        std::array<int, kMaxGunSlots> rounds{}; // this frame's new ones
    };

    void count(const GunScene& scene, const Rules& rules, int you, bool from_cockpit,
               const GunClocks& clocks);
    [[nodiscard]] Voice* voice_of(int body) noexcept;

    std::array<Voice, kMaxOtherGuns> voices_{};
    std::vector<Count> counts_; // by body
    RoundCounts shots_;
    GunClocks clocks_;
    bool started_ = false;   // `clocks_` is a count's
    bool came_back_ = false; // one came back, last at `back_at_` (one a tick)
    std::uint32_t back_at_ = 0;
    std::vector<HeardRank> ranked_;
    std::vector<int> heard_;
    std::vector<CrowdOne> crowd_; // as heard_
    // Where you heard them from last: the plane the view follows, and your cockpit or the camera.
    int eye_ = -1;
    HearFrom from_ = HearFrom::Nowhere;
};

} // namespace wof
