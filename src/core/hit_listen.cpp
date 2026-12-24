#include "core/hit_listen.hpp"

#include <algorithm>
#include <cmath>

#include "core/hash.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// The most hits kept between two frames (a stalled frame's ticks are capped, core/fixed_step.hpp).
constexpr std::size_t kMaxStruck = 1024;
// A hit's delay is never counted from further back than this many ticks.
constexpr int kMaxTickDelay = 15;

} // namespace

VoiceParams hits_on_you_heard(HearMode mode, const SoundParams& p) noexcept {
    // Your guns' loudness, from your cockpit (own_guns_heard), but never through it: it's your own
    // plane that's struck. Only your wounds dull it (SoundParams::own_hits_hz).
    VoiceParams v;
    v.gain = std::clamp(
        p.hits_on_you * (mode == HearMode::Simulation ? p.sim_own_guns : p.own_guns), 0.0f, 2.0f);
    v.muffle_hz = p.own_hits_hz;
    return v;
}

HitBody hits_on_you_body(HearMode mode) noexcept {
    return mode == HearMode::Simulation ? HitBody::Airframe : HitBody::None;
}

std::int32_t hit_pan(Part part, const SoundParams& p) noexcept {
    const float edge = std::clamp(p.pan_edge, 0.0f, 1.0f);
    const float pan = part == Part::LeftWing ? -edge : part == Part::RightWing ? edge : 0.0f;
    return static_cast<std::int32_t>(std::lround(pan * static_cast<float>(kUnity)));
}

VoiceParams outside_hits_heard(HitsBy by, float distance_u, const Muffle& outside,
                               const SoundParams& p) noexcept {
    return outside_shots_heard(by == HitsBy::You ? p.your_hits : p.other_hits, distance_u, outside,
                               p);
}

int hit_shots(Calibre calibre, HitSurface surface, bool armour, int variant, std::int32_t pan,
              std::int32_t delay, std::int32_t gap, std::array<HitShot, 2>& out) noexcept {
    HitShot h;
    h.calibre = static_cast<std::uint8_t>(calibre);
    h.surface = static_cast<std::uint8_t>(surface);
    h.variant = static_cast<std::uint8_t>(variant);
    h.pan = pan;
    h.delay = delay;
    h.gap = gap;
    out[0] = h;
    if (!armour) {
        return 1;
    }
    out[0].surface = static_cast<std::uint8_t>(HitSurface::Armour);
    h.gain = gain_of_cdb(kArmourSkinCdb);
    h.gap = 0; // at once, with the plate's
    out[1] = h;
    return 2;
}

int next_variant(int body, int part, int count, int last) noexcept {
    const auto r = static_cast<std::uint32_t>(hash2(0x68697473ull, body * 16 + part, count, 3));
    if (last < 0) {
        return static_cast<int>(r % static_cast<std::uint32_t>(kHitVariants));
    }
    return (last + 1 + static_cast<int>(r % static_cast<std::uint32_t>(kHitVariants - 1))) %
           kHitVariants;
}

// ---- The ticks ----

void HitListen::start_over() noexcept {
    struck_.clear();
    ticks_ = 0;
    wing_hits_.clear();
    started_ = false;
    cockpit_ = false;
    left_ = false;
}

void HitListen::collect(const World& world, const Rules& rules, int you, int eye,
                        const GunClocks& clocks) {
    // A clock that starts again (a new battle) or changes (a game joined or left): afresh.
    if (started_ && (clocks_.joined != clocks.joined || clocks.own < clocks_.own ||
                     clocks.shown < clocks_.shown)) {
        start_over();
        afresh_ = true;
    }
    const std::uint32_t passed = started_ ? clocks.shown - clocks_.shown : 1;
    started_ = true;
    clocks_ = clocks;
    const auto count = static_cast<int>(world.bodies.size());
    wing_hits_.resize(world.bodies.size(), 0);

    // Whether this tick's hits are heard from your cockpit. The hit that brings you down has done
    // so by now, so those up to the tick it did count too: in a joined game the host's word of your
    // plane is the newest snapshot's, ahead of the hits, which are the tick shown's.
    const bool in = you >= 0 && you < count && eye == you &&
                    in_the_fight(world.bodies[static_cast<std::size_t>(you)]);
    if (in) {
        left_ = false;
    } else if (cockpit_) {
        left_ = true;
        left_at_ = std::max(clocks.gunner, clocks.shown);
    }
    cockpit_ = in;
    const bool from_cockpit = in || (left_ && clocks.shown <= left_at_);

    // After a long gap the host's events come all at once: those are let go, as its rounds are.
    if (passed <= kGunJumpTicks) {
        for (const Event& e : world.events) {
            if (e.kind != EventKind::RoundHitPlane || e.who < 0 || e.who >= count) {
                continue;
            }
            int& wings = wing_hits_[static_cast<std::size_t>(e.who)];
            const std::optional<PlaneHit> hit = plane_hit_of(e, world, rules, wings);
            if (!hit) {
                continue;
            }
            if (hit->part == Part::LeftWing || hit->part == Part::RightWing) {
                ++wings;
            }
            if (struck_.size() < kMaxStruck) {
                const Lane lane = !from_cockpit      ? Lane::Others
                                  : hit->body == you ? Lane::OnYou
                                  : hit->by == you   ? Lane::Yours
                                                     : Lane::Others;
                struck_.push_back({lane, ticks_, *hit});
            }
        }
    }
    ticks_ = std::min(ticks_ + 1, kMaxTickDelay);
}

// ---- The frame ----

bool HitListen::struck(Lane lane, int body) const noexcept {
    return std::any_of(struck_.begin(), struck_.end(), [lane, body](const Struck& s) {
        return s.lane == lane && s.hit.body == body;
    });
}

int HitListen::stream_of(Lane lane, int body, bool fresh) const noexcept {
    if (lane == Lane::OnYou) {
        return kHitsOnYou;
    }
    const int from = lane == Lane::Yours ? 1 : 1 + kMaxYourTargets;
    const int to = lane == Lane::Yours ? 1 + kMaxYourTargets : kHitStreams;
    int free = -1;
    for (int i = from; i < to; ++i) {
        const Stream& s = streams_[static_cast<std::size_t>(i)];
        if (s.on && s.body == body) {
            return i;
        }
        free = !s.on && free < 0 ? i : free;
    }
    return fresh ? free : -1;
}

void HitListen::stop(int stream, std::vector<HitStreamAction>& out) {
    Stream& s = streams_[static_cast<std::size_t>(stream)];
    if (s.on && !s.cut) {
        HitStreamAction a;
        a.kind = HitStreamAction::Kind::Stop;
        a.stream = stream;
        a.body = s.body;
        out.push_back(a);
    }
    s = Stream{};
}

void HitListen::stop_all(std::vector<HitStreamAction>& out) {
    for (int i = 0; i < kHitStreams; ++i) {
        stop(i, out);
    }
    start_over();
    afresh_ = false;
    came_back_ = false;
}

void HitListen::forget(int stream) noexcept {
    if (stream >= 0 && stream < kHitStreams) {
        streams_[static_cast<std::size_t>(stream)] = Stream{};
    }
}

void HitListen::dropped(int stream) noexcept {
    if (stream == kHitsOnYou) {
        forget(stream);
    } else if (stream > 0 && stream < kHitStreams) {
        Stream& s = streams_[static_cast<std::size_t>(stream)];
        s.cut = s.on;
    }
}

void HitListen::send_hits(int stream, Lane lane, std::uint32_t own, const SoundParams& p,
                          std::vector<HitStreamAction>& out) {
    Stream& s = streams_[static_cast<std::size_t>(stream)];
    HitStreamAction a;
    a.kind = HitStreamAction::Kind::Hits;
    a.stream = stream;
    a.body = s.body;
    const auto flush = [&]() {
        if (a.count > 0) {
            out.push_back(a);
            a.count = 0;
        }
    };
    for (int tick = 0; tick <= kMaxTickDelay; ++tick) {
        const auto mine = [&](const Struck& x) {
            return x.lane == lane && x.hit.body == s.body && x.tick == tick;
        };
        const auto landed = static_cast<int>(std::count_if(struck_.begin(), struck_.end(), mine));
        if (landed == 0) {
            continue;
        }
        const int n = std::min(landed, kMaxHitsATick);
        const std::int32_t gap = kGunTickSamples / n;
        int k = 0;
        for (const Struck& x : struck_) {
            if (k == n) {
                break;
            }
            if (!mine(x)) {
                continue;
            }
            s.last = next_variant(s.body, static_cast<int>(x.hit.part), s.count++, s.last);
            std::array<HitShot, 2> shots{};
            const std::int32_t delay = tick * kGunTickSamples + k * gap;
            const int layers =
                hit_shots(x.hit.calibre, x.hit.surface, x.hit.armour, s.last,
                          lane == Lane::OnYou ? hit_pan(x.hit.part, p) : 0, delay, gap, shots);
            if (a.count + layers > static_cast<int>(a.shots.size())) {
                flush();
            }
            for (int l = 0; l < layers; ++l) {
                const HitShot& shot = shots[static_cast<std::size_t>(l)];
                a.shots[static_cast<std::size_t>(a.count++)] = shot;
                const int tail = hit_table_ms(static_cast<Calibre>(shot.calibre),
                                              static_cast<HitSurface>(shot.surface));
                const std::uint32_t until =
                    own + static_cast<std::uint32_t>(tick + tail * kTicksPerSecond / 1000 + 1 +
                                                     kHitStopTicks);
                s.until = std::max(s.until, until);
            }
            ++k;
        }
    }
    flush();
}

void HitListen::plan(std::span<const Body> drawn, const Listener& listener, const SoundParams& p,
                     const GunClocks& clocks, bool allowed, int room, bool engines_waiting,
                     std::vector<HitStreamAction>& out) {
    if (afresh_) {
        for (int i = 0; i < kHitStreams; ++i) {
            stop(i, out);
        }
        afresh_ = false;
        came_back_ = false;
    }
    const Ear ear = ear_of(drawn, listener, p);
    if (ear.from == HearFrom::Nowhere || !allowed) {
        // Nothing heard: no stream, and these hits are gone; where you were is kept, for when the
        // Guns volume comes back up.
        for (int i = 0; i < kHitStreams; ++i) {
            stop(i, out);
        }
        struck_.clear();
        ticks_ = 0;
        return;
    }
    const auto count = static_cast<int>(drawn.size());

    // What's played out stops; and hits on you start afresh in another Sound Mode, as what's under
    // them changes.
    for (int i = 0; i < kHitStreams; ++i) {
        const Stream& s = streams_[static_cast<std::size_t>(i)];
        if (s.on && (static_cast<std::int32_t>(clocks.own - s.until) > 0 ||
                     (i == kHitsOnYou && s.mode != listener.mode))) {
            stop(i, out);
        }
    }

    int left = room; // less those started here
    // One stream: started if it isn't on (or is back from being dropped), set where it has moved,
    // and given its hits.
    const auto serve = [&](Lane lane, int body, const VoiceParams& heard, bool moves) {
        const bool hits = struck(lane, body);
        const int i = stream_of(lane, body, hits);
        if (i < 0) {
            return; // nothing to play, or more planes than you can hit at once
        }
        Stream& s = streams_[static_cast<std::size_t>(i)];
        if (!s.on && !hits) {
            return;
        }
        bool starts = !s.on;
        if (s.cut) {
            // Dropped: back with its next hits once there's room and no engine waits for it, one a
            // tick, as a plane's guns come back.
            const bool again = s.back && clocks.own - s.back_at < kBackAgainTicks;
            if (!hits || left <= 0 || engines_waiting || again ||
                (came_back_ && back_at_ == clocks.own)) {
                if (hits) { // still being hit: still waiting
                    s.until = std::max(s.until, clocks.own + kHitStopTicks);
                }
                return;
            }
            came_back_ = true;
            back_at_ = clocks.own;
            s.cut = false;
            s.back = true;
            s.back_at = clocks.own;
            starts = true;
        }
        HitStreamAction a;
        a.stream = i;
        a.body = body;
        a.params = heard;
        if (starts) {
            --left;
            s.on = true;
            s.body = body;
            s.mode = listener.mode;
            a.kind = HitStreamAction::Kind::Start;
            a.keep = lane == Lane::OnYou;
            a.wide = lane == Lane::OnYou;
            a.under = lane == Lane::OnYou ? hits_on_you_body(listener.mode) : HitBody::Air;
            a.gun = gun_params_of(p);
            out.push_back(a);
            s.sent = heard;
        } else if (moves && worth_sending(s.sent, heard)) {
            a.kind = HitStreamAction::Kind::Set;
            out.push_back(a);
            s.sent = heard;
        }
        if (hits) {
            send_hits(i, lane, clocks.own, p, out);
        }
    };

    // On you. (Once you've left your cockpit it rings out as it was heard there.)
    const bool cockpit = ear.from == HearFrom::Cockpit;
    serve(Lane::OnYou, listener.you, hits_on_you_heard(listener.mode, p), cockpit);

    // On other planes, yours and others' alike: by distance, pan and Doppler, through the air and
    // your cockpit.
    const auto nearness = [&](int body) {
        const Body& b = drawn[static_cast<std::size_t>(body)];
        return distance_gain(heard_distance(b.x - ear.at.x, b.y - ear.at.y, b.z - ear.at.z, p), p);
    };
    const auto from_outside = [&](HitsBy by, int body) {
        const Body& b = drawn[static_cast<std::size_t>(body)];
        const SoundPoint from = body_point(b, p);
        const float away =
            heard_distance(from.x - ear.at.x, from.y - ear.at.y, from.z - ear.at.z, p);
        VoiceParams v = outside_hits_heard(by, away, ear.outside, p);
        v.pan = sound_pan(listener.xf.at(b.x, b.y, b.z).x, listener.view_w, p);
        v.pitch = doppler_ratio(ear.at, from, p);
        return v;
    };

    // Yours: each plane struck now, or with a stream, in range. (Once you've left your cockpit they
    // ring out as they were heard there.)
    heard_.clear();
    for (int i = 1; i <= kMaxYourTargets; ++i) {
        const Stream& s = streams_[static_cast<std::size_t>(i)];
        if (s.on) {
            heard_.push_back(s.body);
        }
    }
    for (const Struck& x : struck_) {
        if (x.lane == Lane::Yours &&
            std::find(heard_.begin(), heard_.end(), x.hit.body) == heard_.end()) {
            heard_.push_back(x.hit.body);
        }
    }
    for (const int body : heard_) {
        const int playing = stream_of(Lane::Yours, body, false);
        const float gain = body >= 0 && body < count ? nearness(body) : 0.0f;
        if (gain > 0.0f && (playing >= 0 || gain >= kStartGain)) {
            serve(Lane::Yours, body, from_outside(HitsBy::You, body), cockpit);
        } else if (playing >= 0) {
            stop(playing, out); // out of range, or gone
        }
    }

    // Others' on others (from the camera, everyone's on anyone): the nearest.
    ranked_.clear();
    for (int body = 0; body < count; ++body) {
        const bool playing = stream_of(Lane::Others, body, false) >= 0;
        if (!playing && !struck(Lane::Others, body)) {
            continue;
        }
        const float gain = nearness(body);
        if (gain <= 0.0f || (!playing && gain < kStartGain)) {
            continue;
        }
        ranked_.push_back({body, playing ? gain * kKeepHeard : gain});
    }
    take_loudest(ranked_, std::clamp(p.hit_voices, 0, kMaxOtherHits), heard_);
    for (int i = 1 + kMaxYourTargets; i < kHitStreams; ++i) {
        const Stream& s = streams_[static_cast<std::size_t>(i)];
        if (s.on && std::find(heard_.begin(), heard_.end(), s.body) == heard_.end()) {
            stop(i, out); // out of range, out-ranked or gone
        }
    }
    for (const int body : heard_) {
        serve(Lane::Others, body, from_outside(HitsBy::Others, body), true);
    }

    struck_.clear();
    ticks_ = 0;
}

} // namespace wof
