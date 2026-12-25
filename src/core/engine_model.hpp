#pragma once

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

#include "core/engine_fault.hpp"
#include "core/engine_spec.hpp"
#include "core/synth.hpp"

namespace wof {

// The engine model (#419; design/sound_engine_model.md, The model): one piston engine rendered
// from its real spec (core/engine_spec.hpp) and its plane's row, sample by sample, as the parts
// of a real one sound:
//
//   crank clock (rpm x a slow wander) -> firing events in the real order and angles, each
//   cylinder's pulse its trim's size with a random jitter in size and timing -> the exhaust pulse
//   (a sharp spike, its decay and a dip) -> the outlets' groups (a vee's banks; a radial's left,
//   right and under), each pulse arriving as late as its group's pipe is long -> each group's
//   ring (its stub's or pipe's quarter-wave) with the turbulent flow noise each pulse carries,
//   and the outlets' formants on them all -> + afterfire pops after a throttle chop or in a dive
//   with the throttle back -> (a turbo's muffle on all of that, and a shrouded plane's: the
//   Mosquito's flame-damping shrouds, decided 44) -> + the supercharger's whine
//   (only with a vane count, which no spec gives: decided 38) and a cooling fan's hum (each silent
//   as the crank stops, and faded out between 16 and 20 kHz) -> + the prop (blade-pass harmonics
//   from its helical tip Mach, and its blades' noise) -> (the spec's high-cut, times the tuning's
//   sound.engine_highcut as a recipe's: decided 50) -> one sample
//
// Integer maths only (Q16, the synth's sine table, xorshift noise, two-pole filters), so a spec and
// its inputs give the same samples on every compiler; tests/test_engine_model.cpp pins them with
// golden hashes. It allocates nothing and takes no lock once started, so the audio thread can run
// it (src/game/CLAUDE.md). Position (the outlets' delays by where the listener is, each part's
// angle pattern, Doppler, the cockpit) comes with build plan D, so it's heard as from a fixed
// place abeam, every group alike, the prop at its plane's angle.

// The control rate: inputs, wander, the pulse's shape, the prop's harmonics and the afterfire
// are worked out once every this many samples (5.3 ms). The pulse's table is kMaxPulseSamples
// long (core/engine_spec.hpp: 42.7 ms).
inline constexpr int kEngineBlock = 256;
// Pulses sounding at once, a long pipe's wait included: enough for the most the parser allows
// (24 events, a pulse at the 42.6 ms limit, the longest pipe) at 4,000 rpm (the game's highest
// rated, the Sabre IV) with its wander and timing at their limits, and a chop's pops
// (tests/test_engine_model.cpp checks none is dropped). Past it one is dropped, and counted.
inline constexpr int kMaxActivePulses = 72;
inline constexpr int kPropTable = 256;
inline constexpr int kPropHarmonics = 12;
inline constexpr int kEngineGroups = kMaxOutletGroups; // the outlets' groups

// The plane's side of an engine: its game row (core/engine_sound.cpp: rated rpm, blades,
// reduction, its prop's diameter, decided 9, and whether its exhausts are shrouded, decided 44).
struct EngineRow {
    int rated_rpm = 0;
    int blades = 0;
    int reduction = 0;   // prop turns per crank turn, ten-thousandths (0.477 is 4770)
    int prop_mm = 0;     // the prop's diameter
    bool shroud = false; // flame-damping shrouds over its exhausts (the Mosquito's)

    friend constexpr bool operator==(const EngineRow&, const EngineRow&) = default;
};

// What the model is given each frame (design/sound_engine_model.md, The model's inputs): the
// shared rpm model's rpm and load (core/engine_revs.hpp, build plan C), and what the afterfire and
// the prop's tips need. Set any time; the model glides to them over a control block or so.
struct EngineInputs {
    std::int32_t rpm = 0;  // the crank's rpm, Q16 (0: stopped, no firing)
    std::int32_t load = 0; // how hard it works, Q16 0..1: closed throttle 0, full boost 1
    // Q16 0..1: the prop turning the engine, throttle back in a dive (decided 47,
    // core/engine_listen.hpp overrun_of): afterfire pops at its share of the spec's rate, at any
    // rpm it turns at (a closed throttle's idle too), as long as it lasts.
    std::int32_t overrun = 0;
    std::int32_t airspeed = 0; // m/s: the prop tips' forward speed (helical tip Mach)
    // Whether its cylinders fire: one switched off as its plane lands or crashes still turns while
    // its revs spin down, its prop and fan heard, but nothing fires and nothing pops (the review of
    // build plan B, note 7). One that stops in the air dies as `faults` say instead.
    bool firing = true;
    // The spec's `highcut` times this (Q16, kMinHighcutScale..kMaxHighcutScale): the tuning's
    // sound.engine_highcut (decided 50), as a recipe's high-cut (core/synth.hpp,
    // EngineTune::highcut), gliding there over kGlideSamples. A spec with no `highcut` line cuts
    // nothing, as a recipe without one.
    std::int32_t highcut = kUnity;
    // What's wrong with it (#410, core/engine_fault.hpp): firings missed, a knock, the last of its
    // fuel, and how it dies. Dying, its `rpm` and `load` are what it had as it stopped (not
    // `firing` any more), and the fault takes them down from there. With none it plays exactly as
    // without.
    EngineFaults faults{};
    // Its loudness (Q16): an engine that races as its plane falls gets far louder by itself, over
    // full scale, so it's held down here, before its samples are cut to 16 bits, and never by its
    // voice's gain after (that only turns down a crackle). It glides over a block.
    std::int32_t level = kUnity;

    friend constexpr bool operator==(const EngineInputs&, const EngineInputs&) = default;
};

// A resonance as the model plays it: centre (milli-Hz; 0 none), Q (Q16) and gain (Q16, linear).
struct EngineResonance {
    std::int32_t mhz = 0;
    std::int32_t q = kUnity;
    std::int32_t gain = 0;
};

// A spec and its plane's row as the model plays them: plain numbers, immutable once built, so the
// game thread builds one and hands it to the audio thread (build plan C).
struct EngineBuild {
    int events = 0;
    std::array<std::uint32_t, kMaxEngineEvents> event_phase{}; // where in the cycle (2^32 is 720)
    std::array<std::uint8_t, kMaxEngineEvents> event_group{};  // the outlets' group it sounds from
    std::array<std::int32_t, kMaxEngineEvents> event_gain{};   // its trim, Q16 linear
    std::int32_t rated_rpm = 0;
    std::int32_t idle_rpm = 0;
    std::int32_t rise_us = 0;
    std::int32_t decay_us = 0;
    std::int32_t dip = 0;                 // Q16
    std::int32_t closed = kDefaultClosed; // a firing's size at a closed throttle, Q16
    // The outlets' groups in use (0 to groups - 1: a vee's two banks, a radial's named groups in
    // the order left, right, under), each with its ring (its stub's or pipe's; mhz 0: none) and
    // how many samples later than the quickest group's its pulses arrive.
    int groups = 1;
    std::array<EngineResonance, kEngineGroups> ring{};
    std::array<std::int32_t, kEngineGroups> delay{};
    // The formants, on every group's sound.
    int resonances = 0;
    std::array<EngineResonance, kMaxFormants> resonance{};
    std::int32_t direct = kUnity; // Q16
    std::int32_t flow = 0;
    std::int32_t jitter = 0;
    std::int32_t timing = 0;
    std::int32_t wander = 0;
    std::int32_t wander_mhz = 0;
    std::int32_t afterfire = 0;
    std::int32_t afterfire_mhz = 0;
    std::int32_t afterfire_ms = 0;
    // The supercharger's whine: each stage's tone per crank turn (vanes x the high gear, Q16; 0:
    // none) and its level at full load (Q16 linear).
    int whines = 0;
    std::array<std::int64_t, kMaxStages> whine_per_turn{};
    std::int32_t whine_level = 0;
    // A cooling fan's hum: its tone per crank turn (blades x its ratio, Q16; 0: none) and its level
    // at rated rpm (Q16 linear).
    std::int64_t fan_per_turn = 0;
    std::int32_t fan_level = 0;
    // A turbo's muffle on the exhaust: its low-pass (milli-Hz; 0: none) and level (Q16 linear).
    std::int32_t muffle_mhz = 0;
    std::int32_t muffle_level = kUnity;
    // Flame-damping shrouds' muffle on the exhaust, as the spec has it (its `shroud` line, else
    // kDefaultShroudMhz and kDefaultShroudCdb), played only on a shrouded plane's row (`shrouded`).
    std::int32_t shroud_mhz = kDefaultShroudMhz;
    std::int32_t shroud_level = kUnity;
    bool shrouded = false;
    // The prop: blade-passes per crank turn (Q16), blades, diameter.
    std::int64_t blade_pass_per_turn = 0;
    int blades = 0;
    int prop_mm = 0;
    std::int32_t highcut_mhz = 0;
};

// The build of `spec` for an engine of `row`.
[[nodiscard]] EngineBuild build_engine(const EngineSpec& spec, const EngineRow& row) noexcept;
// A build's plane side set to `row` (its rated rpm, prop and shrouds): the spec's build is made
// once on the game thread, and each plane's engine is that build on its own row.
void set_row(EngineBuild& build, const EngineRow& row) noexcept;

// An exhaust pulse's shape as the model plays it (design/sound_engine_model.md, The model's
// numbers): a raised-cosine rise, a decay to e^-6, and a dip that brings the flow back to nothing
// (its whole area 0), 32767 at the spike's top. Stretched at low rpm and low load; one the stretch
// makes longer than the table is the pulse that fills it (its rise and decay in the spec's own
// proportion, the same however far it's stretched), so it always ends at the dip's own end, near 0.
struct EnginePulse {
    std::array<std::int16_t, kMaxPulseSamples> table{};
    std::int32_t length = 0; // samples in use
    // The shape the table holds (256ths of a sample; the dip Q16): a pulse asked for again with
    // the same shape keeps the table as it is.
    std::int64_t rise_q8 = 0;
    std::int64_t tau_q8 = 0;
    std::int64_t dip = 0;
    // Its decay as the rpm and load stretch it, 256ths of a sample, before any shortening to fit
    // the table: the flow noise's measure (it isn't in the table).
    std::int64_t decay_q8 = 0;
};

// The pulse of `build` at `rpm` and `load` (both Q16) into `out` (built only if its shape changed).
void engine_pulse(const EngineBuild& build, std::int64_t rpm, std::int64_t load,
                  EnginePulse& out) noexcept;

// dB (hundredths) as a Q16 gain: 10^(cdb / 2000), integer maths only (-96 dB to +24).
[[nodiscard]] std::int32_t gain_of_cdb(std::int32_t cdb) noexcept;

// An engine's random seed (design/sound_engine_model.md, Determinism): from its variant's name,
// which of the plane's engines it is (0 the left or only one, 1 the right) and its voice, never the
// clock.
[[nodiscard]] std::uint32_t engine_seed(std::string_view variant, int engine, int voice) noexcept;

// A two-pole band-pass (the trapezoidal state-variable kind, as the synth's Svf) of any Q,
// normalised to a gain of 1 at its centre. Fixed point, stable from 10 Hz to 20 kHz.
class Resonator {
  public:
    void set(std::int32_t mhz, std::int32_t q) noexcept; // q Q16, 0.3 to 20
    [[nodiscard]] std::int32_t band(std::int32_t x) noexcept;
    void clear() noexcept { ic1_ = ic2_ = 0; }

  private:
    std::int64_t a1_ = 0; // Q28
    std::int64_t a2_ = 0;
    std::int64_t a3_ = 0;
    std::int64_t k_ = 0;
    std::int64_t ic1_ = 0;
    std::int64_t ic2_ = 0;
};

class EngineModel {
  public:
    // Starts the engine running at `in` (no glide), with `seed` its own randomness: two engines of
    // the same spec never fire in step (a twin's, two planes'). Allocates nothing.
    void start(const EngineBuild& build, std::uint32_t seed, const EngineInputs& in) noexcept;
    // The same, the build set to a plane's `row` (set_row) as it's copied: the game's way, one
    // build a family and each plane's engine on its own row (build plan C).
    void start(const EngineBuild& build, const EngineRow& row, std::uint32_t seed,
               const EngineInputs& in) noexcept;
    // New inputs: rpm glides there over a control block, load over a few, each ending exactly on
    // it.
    void set(const EngineInputs& in) noexcept { target_ = in; }
    [[nodiscard]] const EngineInputs& inputs() const noexcept { return target_; }

    // The next `count` samples into `out`.
    void render(std::int16_t* out, int count) noexcept;
    // Samples played since the start.
    [[nodiscard]] std::int64_t position() const noexcept { return now_; }
    // Firings and pops dropped since the start for want of room (kMaxActivePulses): none, for any
    // spec the parser takes up to 4,000 rpm.
    [[nodiscard]] std::int64_t dropped() const noexcept { return dropped_; }
    // Samples over 16 bits, so cut flat, since the start: a crackle if there are many.
    [[nodiscard]] std::int64_t cut() const noexcept { return over_; }
    // Whether a fault has any part in what it plays (#410): not once it's whole again.
    [[nodiscard]] bool hurt() const noexcept { return hurt_; }
    // The load as it glides to its input's (Q16).
    [[nodiscard]] std::int64_t load() const noexcept { return load_; }
    // Stopped and done: its crank still (rpm 0), no pulse or pop sounding, so nothing it plays
    // moves any more (its filters may hold their last bit, -2 of 32,767 at most): a voice playing
    // it can go. Not a wait for exact silence, which a two-pole filter may never reach. One that
    // died and is meant to run again (patched up, or another plane's in its place) isn't: the mixer
    // renders no silent engine, so it would never wake.
    [[nodiscard]] bool silent() const noexcept {
        const bool dead = fault_.over() && !target_.firing;
        return rpm_ == 0 && inc_ == 0 && (target_.rpm <= 0 || dead) && active_ == 0 &&
               pop_count_ == 0 && (!fault_.on() || dead);
    }

  private:
    struct Pulse {
        std::int32_t t = 0;    // samples into the pulse (below 0: still coming down its pipe)
        std::int32_t amp = 0;  // Q16 of a full-load pulse
        std::int32_t flow = 0; // the turbulence it brings as it arrives (Q16 of a full-load pulse)
        std::uint8_t group = 0;
    };
    struct Pop {
        std::int64_t at = 0;
        std::int32_t amp = 0;
        std::uint8_t group = 0;
    };

    void begin(std::uint32_t seed, const EngineInputs& in) noexcept;
    // The high-cut's cutoff (milli-Hz) at a scale (Q16): the spec's times it.
    [[nodiscard]] std::int32_t highcut_at(std::int64_t scale) const noexcept;
    // Whether its cylinders fire: as the input says, but dying, as long as the fault lets them.
    [[nodiscard]] bool firing() const noexcept {
        return hurt_ && fault_.ending() ? fault_.fires() : target_.firing;
    }
    // An engine with no cylinders (EngineBuild::events 0), only its pops (core/engine_pops.hpp):
    // whether none is due and the last has rung out, so it's exactly silent, and costs next to
    // nothing, till the next. `x` its last sample.
    [[nodiscard]] bool resting() const noexcept {
        return b_.events == 0 && quiet_ >= kPopsRest && active_ == 0 && pop_count_ == 0;
    }
    void rest_after(std::int32_t x) noexcept;
    void control() noexcept;
    void build_pulse() noexcept;
    void build_prop() noexcept;
    void fire(int event) noexcept;
    void add_pulse(std::int32_t amp, std::int32_t flow, std::uint8_t group) noexcept;
    std::int32_t next_random() noexcept; // 0..65535, the events' stream
    std::int32_t noise() noexcept;       // -32768..32767, the noises' stream
    std::int32_t normal() noexcept;      // about N(0, 1) in Q16, within 3, the events' stream
    std::int32_t sample() noexcept;

    EngineBuild b_;
    EngineInputs target_;
    EngineFault fault_;
    bool hurt_ = false; // it has a fault, or the last of one still sounds
    std::uint32_t rng_ = 1;
    std::uint32_t noise_rng_ = 1;
    std::int64_t now_ = 0;
    int block_pos_ = 0;
    std::int64_t dropped_ = 0;
    // The crank: rpm (Q16) now and where the block glides it, the wander, the phase step.
    std::int64_t rpm_ = 0;
    std::int64_t load_ = 0; // smoothed, Q16
    std::int32_t wander_from_ = 0;
    std::int32_t wander_to_ = 0;
    std::int32_t wander_t_ = 0;
    std::int32_t wander_len_ = 1;
    std::int32_t wander_now_ = 0;
    std::int64_t inc_ = 0;      // phase a sample (2^32 a cycle)
    std::int64_t inc_step_ = 0; // its glide over the block
    // The level: where this block takes it (Q16), where it is (Q32) and its step a sample; and
    // whether there's any to take off.
    std::int32_t level_to_ = kUnity;
    std::int64_t level_at_ = std::int64_t{kUnity} << 16u;
    std::int64_t level_step_ = 0;
    bool held_ = false;
    std::int64_t over_ = 0;    // samples cut flat
    std::int64_t inc_to_ = 0;  // where the block ends: the next starts exactly there
    std::int64_t to_next_ = 0; // phase to the next event
    int next_event_ = 0;
    std::int64_t shift_ = 0; // the next event's timing shift
    // The pulse's shape and what it was built for.
    EnginePulse pulse_{};
    std::int64_t pulse_rpm_ = -1;
    std::int64_t pulse_load_ = -1;
    std::array<Pulse, kMaxActivePulses> pulses_{};
    int active_ = 0;
    // Each group's flow-noise envelope (Q16 of a full-load pulse) and ring; the formants.
    std::array<std::int64_t, kEngineGroups> flow_env_{};
    std::int64_t flow_decay_ = 0; // Q30 a sample
    std::array<Svf, kEngineGroups> flow_cut_{};
    std::array<Resonator, kEngineGroups> ring_{};
    std::array<Resonator, kMaxFormants> res_{};
    // Afterfire: the chop's memory, how long it lasts yet, pops due.
    std::int64_t load_hold_ = 0;
    std::int32_t after_left_ = 0; // control blocks
    std::array<Pop, 8> pops_{};
    int pop_count_ = 0;
    static constexpr int kPopsRest = 480; // samples next to nothing (10 ms) that end a pop
    int quiet_ = kPopsRest;
    // ... or half a second after the last of it, with only what the filters' rounding holds left (a
    // few of 32,767: three filters in a row may never come nearer 0). No pop's own tail is that
    // long.
    static constexpr int kPopsGone = 24'000;
    static constexpr std::int32_t kPopsHeld = 8;
    int gone_ = 0;
    // The turbo's muffle, and the shrouds'.
    Svf muffle_;
    Svf shroud_;
    // The whine's phases, the fan's, the prop's phase and table (and what it was built for), its
    // blades' noise.
    std::array<std::uint32_t, kMaxStages> whine_phase_{};
    std::int64_t whine_amp_ = 0;
    std::array<std::int32_t, kMaxStages> whine_fade_{}; // each stage's, near 20 kHz (Q16)
    std::uint32_t fan_phase_ = 0;
    std::int64_t fan_amp_ = 0;
    std::uint32_t prop_phase_ = 0;
    std::array<std::int32_t, kPropTable + 1> prop_{};
    std::int64_t prop_rpm_ = -1;
    std::int64_t prop_load_ = -1;
    std::int64_t prop_air_ = -1;
    std::int64_t blade_noise_amp_ = 0;
    Resonator blade_noise_;
    // The high-cut (the spec's `highcut`; none: nothing cut): two low-passes in a row at it times
    // the input's scale, which glides.
    Glide highcut_scale_;
    std::array<Svf, 2> cut_{};
};

// `count` samples of an engine started at `in` (after `settle` samples let go, while its clock,
// resonators and prop settle), switched to `then` at sample `change_at` (-1: never). For the sound
// sheet's renders and the tests, not the audio thread (it allocates the samples). `dropped`, when
// given, is set to the firings and pops dropped (EngineModel::dropped).
[[nodiscard]] std::vector<std::int16_t> render_engine(const EngineBuild& build, std::uint32_t seed,
                                                      const EngineInputs& in, int count,
                                                      int settle = 0, int change_at = -1,
                                                      const EngineInputs& then = {},
                                                      std::int64_t* dropped = nullptr);

} // namespace wof
