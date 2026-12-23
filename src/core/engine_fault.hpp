#pragma once

#include <array>
#include <cstdint>

#include "core/synth.hpp"

namespace wof {

// An engine that's hurt, and one that dies (#410; design/sound_blasts.md, Engines): what a damaged
// engine does to its own running, sample by sample, and the sounds it makes of its own. One for
// each engine, on the engine model (core/engine_model.hpp) and on a recipe (core/synth.hpp,
// ContinuousVoice::render_hurt) alike.
//
// - What it does to the running: which firings are missed; the short cuts of a cough, or of the
//   last of the fuel; how fast the crank still turns as it dies. The model drops those firings one
//   by one; a recipe has no single firings, so it gets short dropouts and a wavering pitch instead.
// - What it adds: a metal knock once a turn; as it dies, a bang, grinding and a clunking stop; a
//   jet's deep thumps; and the pop of an engine that catches again. All of it noise in short bursts
//   through broad filters: no tone, so nothing rings and nothing glides.
// - Its backfires (EngineFaults::bang): what it didn't burn going off in the carburettor or the
//   exhaust, a dry report with a short thump under it. All through its last fuel, most as it cuts
//   out or catches again, at uneven times, now and then two close together and one or two far
//   harder; and with some of a badly hurt engine's coughs, softer. Never in the other deaths. They
//   have a chance and a noise of their own, so they only ever add to the rest: with none asked for,
//   every other sample is the same.
//
// A death runs on its own clock, in samples, from the moment it's told of one, so late news in a
// joined game never stretches a bang or a grind. Integer maths only, its randomness from the
// engine's seed and never the clock (tests/test_engine_fault.cpp pins it with golden hashes); it
// allocates nothing, so the audio thread can run it. With no fault nothing here is run at all, and
// the engine plays sample for sample as it always did.

// How an engine dies.
enum class EngineEnd : std::uint8_t {
    None,
    ShotOut,    // a bang, grinding as the revs collapse, and a hard, clunking stop
    BurntOut,   // the knocks bunch up and it seizes
    Starved,    // no fuel: it sputters, catches once or twice, and fades
    JetShotOut, // a few deep thumps and a falling whine
    JetStarved, // it spools down
};

// What's wrong with an engine (the listener's to say, core/engine_listen.hpp). All 0: nothing.
struct EngineFaults {
    std::int32_t miss = 0;   // the share of its firings missed, Q16
    std::int32_t cough = 0;  // how often it cuts out for a moment, Q16 0..1
    std::int32_t knock = 0;  // how loud its knock is, Q16 (kUnity: as made)
    std::int32_t starve = 0; // how near the end of its fuel it is, Q16 0..1
    // How much it backfires as it coughs or starves, Q16: 2 as the owner chose it (sound.backfire),
    // half that a third fewer and 3 dB softer.
    std::int32_t bang = 0;
    EngineEnd end = EngineEnd::None;
    std::int32_t end_ms = 0; // how long it takes to die

    // (backfires alone are nothing wrong: they come with a cough, or its last fuel)
    [[nodiscard]] constexpr bool any() const noexcept {
        return miss != 0 || cough != 0 || knock != 0 || starve != 0 || end != EngineEnd::None;
    }
    friend constexpr bool operator==(const EngineFaults&, const EngineFaults&) = default;
};

// A hurt engine's sample with its peaks eased under full scale (32,000): as it is up to 24,000,
// then less and less of what's over. A blow on top of an engine at full throttle would be cut flat
// without it.
[[nodiscard]] constexpr std::int32_t under_ceiling(std::int64_t x) noexcept {
    constexpr std::int64_t kKnee = 24'000;
    constexpr std::int64_t kRoom = 8'000;
    const std::int64_t size = x < 0 ? -x : x;
    if (size <= kKnee) {
        return static_cast<std::int32_t>(x);
    }
    const std::int64_t over = size - kKnee;
    const std::int64_t held = kKnee + over * kRoom / (over + kRoom);
    return static_cast<std::int32_t>(x < 0 ? -held : held);
}

// It's worked out once every this many samples (5.3 ms, the engine model's own block).
inline constexpr int kFaultBlock = 256;

class EngineFault {
  public:
    // A new engine, whole.
    void start(std::uint32_t seed) noexcept;
    // What's wrong with it from here on, and whether it's meant to run. A death begins when it's
    // first told of; told again, or of another, it goes on as it was. Dead and meant to run again
    // (another plane in its place), it's whole.
    void set(const EngineFaults& f, bool running) noexcept;
    // A block on. Call it before the block's samples.
    void control() noexcept;

    // Whether there's anything wrong, or anything of it still sounding.
    [[nodiscard]] bool on() const noexcept { return on_; }
    // Nothing wrong, and a recipe's loudness all its own again.
    [[nodiscard]] bool whole() const noexcept { return !on_ && level_ == kUnity; }
    // Dying, or dead.
    [[nodiscard]] bool ending() const noexcept { return end_ != EngineEnd::None; }
    // Dead, and the last of it rung out.
    [[nodiscard]] bool over() const noexcept { return over_; }
    // How fast the crank turns this block, as a share of what it would (Q16).
    [[nodiscard]] std::int64_t turns() const noexcept { return turns_; }
    // Whether its cylinders fire at all this block, and whether this firing is missed (asked once
    // for each).
    [[nodiscard]] bool fires() const noexcept { return open_; }
    // How much of its work it does this block (Q16): none cut out, a third as it sputters.
    [[nodiscard]] std::int32_t work() const noexcept { return work_; }
    [[nodiscard]] bool misses() noexcept;
    // A recipe engine's loudness this sample (Q16): its dropouts, dying away, and `dead` (it
    // stopped without a death to hear) down to nothing, never at once: that would click.
    [[nodiscard]] std::int32_t level(bool dead) noexcept;
    // One dead as its voice starts: silent from the first.
    void hush() noexcept { level_ = 0; }
    // What it adds this sample, the crank having turned `inc` of its cycle (2^32 is two turns).
    [[nodiscard]] std::int32_t next(std::int64_t inc) noexcept;

  private:
    // A short burst of noise between two pitches, up over `rise` samples (metal's) and dying away.
    struct Burst {
        std::int32_t wait = 0; // samples until it starts
        std::int32_t rise = 1;
        std::int32_t at = 0;
        std::int64_t env = 0;   // Q30
        std::int64_t decay = 0; // Q30 a sample
        std::int32_t gain = 0;  // sample units at the noise's full scale
        Svf top;
        Svf bottom;
    };
    struct Part { // one as it's made: pitches (Hz), rise and dying (us), level
        std::int32_t low;
        std::int32_t high;
        std::int32_t rise_us;
        std::int32_t tau_us;
        std::int32_t gain;
    };
    template <std::size_t N, std::size_t M>
    static void strike_in(std::array<Burst, M>& pool, const std::array<Part, N>& parts,
                          std::int32_t share, int after) noexcept;
    template <std::size_t N>
    void strike(const std::array<Part, N>& parts, std::int32_t share, int after) noexcept;
    // What the bursts of a pool sound like this sample, on `noise`.
    template <std::size_t M>
    [[nodiscard]] static std::int64_t sound(std::array<Burst, M>& pool,
                                            std::uint32_t& noise) noexcept;
    // A backfire within the next block or so (`late_ms` later at most), no two alike: `share` of
    // its full loudness; `fuel`, one of the last fuel's, which may be a pair, or one of the hard
    // ones.
    void backfire(std::int32_t share, int late_ms, bool fuel) noexcept;
    // One, by chance (Q16, before how much it backfires is counted in).
    void maybe_backfire(std::int32_t chance, std::int32_t share, int late_ms, bool fuel) noexcept;
    // The next between the cuts and catches, about `ms` on.
    void next_backfire(int ms) noexcept;
    // 0..65535, and low..high, for the backfires alone.
    [[nodiscard]] std::int32_t luck() noexcept;
    [[nodiscard]] std::int32_t luck(std::int32_t low, std::int32_t high) noexcept;
    void begin_end() noexcept;
    void run_end() noexcept;
    void run_gate() noexcept;
    // The knock, the grinding and the bursts, a sample at half the rate.
    [[nodiscard]] std::int32_t metal(std::int64_t inc) noexcept;
    [[nodiscard]] std::int32_t random() noexcept; // 0..65535
    [[nodiscard]] std::int32_t between(std::int32_t low, std::int32_t high) noexcept;
    [[nodiscard]] std::int32_t hiss() noexcept; // -32768..32767

    EngineFaults f_;
    std::uint32_t rng_ = 1;
    std::uint32_t noise_ = 1;
    bool on_ = false;
    bool over_ = false;
    // Whether it fires: open, or cut for a moment, and blocks until that changes (-1: when a chance
    // comes up).
    bool open_ = true;
    int gate_left_ = 0;
    std::int32_t miss_ = 0; // the share of its firings missed now, Q16
    std::int32_t work_ = kUnity;
    int drop_left_ = 0;           // samples of a recipe's dropout
    std::int32_t level_ = kUnity; // gliding, Q16
    std::int32_t fade_ = kUnity;  // the loudness a dying recipe engine is at, Q16
    std::int64_t turns_ = kUnity;
    std::int64_t crank_ = kUnity; // the same, before its wavering
    std::int32_t waver_from_ = 0; // Q16 of the most it wavers
    std::int32_t waver_to_ = 0;
    int waver_at_ = 0;
    int waver_len_ = 1;
    // The death: which, and how many blocks in and long.
    EngineEnd end_ = EngineEnd::None;
    int end_at_ = 0;
    int end_len_ = 0;
    int stage_ = 0;                // the next of its strikes
    std::array<int, 3> due_{};     // the blocks they come at
    std::array<int, 4> catches_{}; // a starved engine's: from, to, from, to
    int quiet_ = 0;                // blocks since anything sounded
    // The knock: where the crank is, and its own filters.
    std::uint32_t phase_ = 0;
    std::int32_t knocks_ = 2; // a cycle: once a turn
    std::int64_t knock_env_ = 0;
    std::int32_t knock_gain_ = 0;
    Svf knock_top_;
    Svf knock_bottom_;
    // The grinding: how loud, and the bite of the metal as it catches.
    std::int32_t grind_ = 0;
    std::int64_t bite_ = 0;
    std::int64_t bite_to_ = 0;
    Svf grind_top_;
    Svf grind_bottom_;
    std::array<Burst, 8> bursts_{};
    // The backfires: their own chance, noise and bursts (three of a pair's at once, and one more
    // over them); how loud they are by how much it backfires; blocks since the last, and until the
    // next between the cuts; and those left before a hard one, and hard ones left.
    std::uint32_t bang_rng_ = 1;
    std::uint32_t bang_noise_ = 1;
    std::array<Burst, 9> bangs_{};
    bool banging_ = false;
    std::int32_t bang_loud_ = kUnity;
    int since_bang_ = 1'000;
    int next_bang_ = 0;
    int hard_in_ = 0;
    int hard_left_ = 0;
    bool last_fuel_ = false;  // its last fuel has begun
    bool cough_bang_ = false; // one comes as this cough ends
    int coughs_ = 0;          // coughs since one last came
    std::int32_t now_ = 0;    // metal's last
    bool between_ = false;    // the next sample is it, not the one between
};

} // namespace wof
