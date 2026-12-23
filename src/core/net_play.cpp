#include "core/net_play.hpp"

#include "core/iso.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace wof {

// --- The host -----------------------------------------------------------------------------------

void InputQueue::add(const Inputs& in) {
    seen_ = std::max(seen_, in.seen);
    const std::uint32_t done = std::max(last_, dropped_);
    for (std::size_t k = 0; k < in.commands.size(); ++k) {
        const std::uint32_t seq = in.first + static_cast<std::uint32_t>(k);
        if (seq <= done) {
            continue; // flown or dropped already
        }
        const auto at = std::lower_bound(queue_.begin(), queue_.end(), seq,
                                         [](const std::pair<std::uint32_t, InputCommand>& e,
                                            std::uint32_t s) { return e.first < s; });
        if (at == queue_.end() || at->first != seq) {
            queue_.insert(at, {seq, in.commands[k]});
        }
    }
    if (queue_.size() > kMaxWaiting) {
        const auto keep = queue_.end() - static_cast<std::ptrdiff_t>(kKeep);
        dropped_ = (keep - 1)->first;
        queue_.erase(queue_.begin(), keep);
    }
}

InputCommand InputQueue::next() {
    if (!queue_.empty()) {
        const auto [seq, cmd] = queue_.front();
        queue_.pop_front();
        last_ = seq;
        held_ = cmd;
        missed_ = 0;
        return cmd;
    }
    if (++missed_ > kHoldTicks) {
        return InputCommand{};
    }
    InputCommand c = held_;
    c.switch_heavy = false;
    c.next_wave = false;
    c.extinguish = false;
    c.sos = false;
    return c;
}

HostSync::HostSync(int seats)
    : queues_(static_cast<std::size_t>(std::max(seats, 1))), sent_(queues_.size()) {}

void HostSync::inputs(int seat, const Inputs& in) {
    if (seat > 0 && static_cast<std::size_t>(seat) < queues_.size()) {
        queues_[static_cast<std::size_t>(seat)].add(in);
    }
}

void HostSync::reset_seat(int seat) {
    if (seat >= 0 && static_cast<std::size_t>(seat) < queues_.size()) {
        queues_[static_cast<std::size_t>(seat)] = InputQueue{};
        sent_[static_cast<std::size_t>(seat)] = {};
    }
}

std::vector<InputCommand> HostSync::commands(const InputCommand& host_own) {
    std::vector<InputCommand> out(queues_.size());
    out[0] = host_own;
    for (std::size_t s = 1; s < queues_.size(); ++s) {
        out[s] = queues_[s].next();
    }
    return out;
}

void HostSync::stepped(const World& w) {
    if (outcomes_.size() < w.bodies.size()) {
        outcomes_.resize(w.bodies.size(), Outcome::Flying);
        ended_.resize(w.bodies.size(), 0);
    }
    for (std::size_t i = 0; i < w.bodies.size(); ++i) {
        const Outcome now = w.bodies[i].outcome;
        if (outcomes_[i] == Outcome::Flying && now != Outcome::Flying) {
            ended_[i] = static_cast<std::uint32_t>(w.tick);
        } else if (now == Outcome::Flying) {
            ended_[i] = 0;
        }
        outcomes_[i] = now;
    }
}

Snapshot HostSync::snapshot(const World& w, int seat) {
    const auto s = static_cast<std::size_t>(seat);
    auto& [before_last, last] = sent_[s];
    // What's new since the one before last: so everything goes twice, unless the player has
    // already said they have it.
    const std::uint32_t since = std::max(queues_[s].seen(), before_last);
    before_last = last;
    last = static_cast<std::uint32_t>(w.tick);
    return make_snapshot(w, seat, queues_[s].ack(), since, ended_);
}

std::uint32_t HostSync::ack(int seat) const noexcept {
    return seat >= 0 && static_cast<std::size_t>(seat) < queues_.size()
               ? queues_[static_cast<std::size_t>(seat)].ack()
               : 0;
}

TickEvents HostSync::events(const World& w) {
    return TickEvents{static_cast<std::uint32_t>(w.tick), w.events};
}

std::optional<FlakNews> HostSync::flak(const World& w) {
    FlakNews news = flak_news(w.flak);
    if (flak_sent_ && same_guns(*flak_sent_, news)) {
        return std::nullopt;
    }
    flak_sent_ = news;
    return news;
}

bool HostSync::snapshot_tick(std::int64_t tick, float snapshot_hz) noexcept {
    const float hz = std::clamp(snapshot_hz, 1.0f, 60.0f);
    const auto every = std::max<std::int64_t>(1, std::lround(60.0f / hz));
    return tick % every == 0;
}

void add_fits(Rules& rules, const GameStart& g) {
    rules.fits.clear();
    rules.fitted.clear();
    for (const Fit& f : g.fits) {
        rules.add_fit(f);
    }
}

// --- A player's game ----------------------------------------------------------------------------

namespace {

// A plane the snapshots haven't shown yet: out of the battle, so nothing draws it.
Body unseen() {
    Body b;
    b.outcome = Outcome::ReturnedHome;
    return b;
}

// Your own guns' rounds and your bombs: flown here at your time, not the others'.
bool own_shot(const Round& r, int you) {
    return r.owner == you && !r.gunner;
}

} // namespace

void ClientSync::start(const GameStart& g, int you, const Rules& rules) {
    *this = ClientSync{};
    you_ = you;
    world_.rng = Rng{g.seed};
    world_.waves.enemy = g.enemy;
    world_.flak.nation = g.enemy;
    world_.match.rules = g.rules; // the game rules (#361): fixed for the battle
    world_.flak.mixed = ticked_nations(g.rules);
    world_.seats.resize(std::max(g.fits.size(), static_cast<std::size_t>(you) + 1));
    for (std::size_t s = 0; s < world_.seats.size(); ++s) {
        const PlaneId type = s < g.fits.size() ? g.fits[s].type : PlaneId::P12E;
        Body b = new_plane(rules, type, 0.0f, 0.0f, 0.0f, static_cast<int>(s));
        b.outcome = Outcome::ReturnedHome; // until the first snapshot
        world_.bodies.push_back(b);
    }
    history_.resize(world_.bodies.size());
    pilots_.resize(world_.bodies.size());
    ended_.resize(world_.bodies.size());
}

void ClientSync::on_snapshot(const Snapshot& s, const Rules& rules) {
    if (world_.seats.empty() || s.you != you_ || (newest_ != 0 && s.tick <= newest_)) {
        return; // not started, not ours, or older than one we have
    }
    newest_ = s.tick;
    ack_ = s.ack;
    world_.waves = s.waves;
    world_.base = s.base;
    {
        // The game rules came with GameStart and aren't in a snapshot (they can't change in a
        // battle), so they're kept.
        const GameRules rules_kept = world_.match.rules;
        world_.match = s.match;
        world_.match.rules = rules_kept;
    }
    world_.seats = s.seats;
    if (world_.bodies.size() < s.bodies) {
        world_.bodies.resize(s.bodies, unseen());
        history_.resize(s.bodies);
        pilots_.resize(s.bodies);
        ended_.resize(s.bodies);
    }
    for (const OtherBody& o : s.others) {
        auto& h = history_[o.index];
        h.emplace_back(s.tick, o.body);
        while (h.size() > kHistory) {
            h.pop_front();
        }
        pilots_[o.index] = o.pilot;
        ended_[o.index] = o.ended;
    }
    world_.pilots.clear();
    for (std::size_t i = 0; i < pilots_.size(); ++i) {
        if (pilots_[i].has) {
            Pilot p;
            p.body = static_cast<int>(i);
            p.duty = pilots_[i].duty;
            p.friendly = pilots_[i].friendly;
            p.leaving = pilots_[i].leaving;
            world_.pilots.push_back(p);
        }
    }
    // New rounds, bombs and flashes: from before this tick, and not in hand already.
    for (const Round& r : s.rounds) {
        if (r.born >= shots_through_) {
            waiting_.push_back(Shot{Shot::Kind::Round, s.tick, r, {}, 0});
        }
    }
    for (const Bomb& b : s.bombs) {
        if (b.born >= shots_through_) {
            waiting_.push_back(Shot{Shot::Kind::Bomb, s.tick, {}, b, 0});
        }
    }
    for (const auto& [gun, fired] : s.flashes) {
        if (fired >= shots_through_) {
            // Shown as the time shown reaches the tick after it fired, when the host's flash began.
            waiting_.push_back(Shot{Shot::Kind::Flash, fired + 1, {}, {}, gun});
        }
    }
    shots_through_ = std::max(shots_through_, s.tick);

    // Your plane: the host's, flown on again with your commands it hasn't flown yet. When this
    // game flew it to just the same place, there's nothing to do.
    const bool in_ring = s.ack <= seq_ && seq_ - s.ack < kRing;
    if (in_ring && s.ack != 0) {
        const Slot& slot = ring_[s.ack % kRing];
        if (slot.seq == s.ack && slot.after == s.own) {
            return;
        }
        ++corrections_;
    }
    Body& own = world_.bodies[static_cast<std::size_t>(you_)];
    const Body before = own;
    own = s.own;
    if (in_ring) {
        for (std::uint32_t q = s.ack + 1; q <= seq_; ++q) {
            Slot& slot = ring_[q % kRing];
            if (slot.seq != q) {
                break;
            }
            fly_own(slot.cmd, rules, false);
            slot.after = world_.bodies[static_cast<std::size_t>(you_)];
        }
    }
    // A small correction is eased in from where it was drawn; a big one jumps.
    const Body& now = world_.bodies[static_cast<std::size_t>(you_)];
    if (before.outcome == Outcome::Flying && now.outcome == Outcome::Flying) {
        ease_x_ += before.x - now.x;
        ease_y_ += before.y - now.y;
        ease_z_ += before.z - now.z;
        if (std::hypot(ease_x_, ease_y_, ease_z_) < kEaseUnderU) {
            ease_left_ = kEaseTicks;
            return;
        }
    }
    ease_x_ = ease_y_ = ease_z_ = 0.0f;
    ease_left_ = 0;
}

void ClientSync::on_events(TickEvents e) {
    // In tick order (they come in order; kept so anyway).
    const auto at =
        std::upper_bound(events_.begin(), events_.end(), e.tick,
                         [](std::uint32_t t, const TickEvents& x) { return t < x.tick; });
    events_.insert(at, std::move(e));
}

void ClientSync::on_flak(const FlakNews& f) {
    FlakField& field = world_.flak;
    field.nation = f.nation;
    field.destroyed = f.destroyed;
    std::vector<FlakGun> guns = f.guns;
    for (std::size_t g = 0; g < guns.size() && g < field.guns.size(); ++g) {
        guns[g].since_fired_s = field.guns[g].since_fired_s; // its muzzle flash carries on
    }
    field.guns = std::move(guns);
}

void ClientSync::fly_own(const InputCommand& cmd, const Rules& rules, bool keep_shots) {
    const auto i = static_cast<std::size_t>(you_);
    if (world_.bodies[i].outcome != Outcome::Flying) {
        return;
    }
    const std::size_t rounds = world_.rounds.size();
    const std::size_t bombs = world_.bombs.size();
    fly_body(world_, rules, i, cmd, false);
    if (!keep_shots) { // flown again: its rounds and bombs went the first time
        world_.rounds.resize(rounds);
        world_.bombs.resize(bombs);
    }
}

// Everything in the air moved on, as the host moves it, but hitting nothing (hits are the host's,
// and come as events): your own guns' rounds and your bombs a tick, at your time; everything else
// `others_ticks`, as far as the time shown moved.
void ClientSync::move_shots(const Rules& rules, std::uint32_t others_ticks) {
    for (Round& r : world_.rounds) {
        const std::uint32_t n = own_shot(r, you_) ? 1 : others_ticks;
        for (std::uint32_t k = 0; k < n && r.life_s > 0.0f && r.z > 0.0f; ++k) {
            r.x += r.vx * kTickSeconds;
            r.y += r.vy * kTickSeconds;
            r.z += r.vz * kTickSeconds;
            r.life_s -= kTickSeconds;
        }
    }
    std::erase_if(world_.rounds, [](const Round& r) { return r.life_s <= 0.0f || r.z <= 0.0f; });
    std::vector<Bomb> bombs;
    bombs.reserve(world_.bombs.size());
    for (Bomb m : world_.bombs) {
        const std::uint32_t n = m.owner == you_ ? 1 : others_ticks;
        bool down = false;
        for (std::uint32_t k = 0; k < n && !down; ++k) {
            float gx = 0.0f;
            float gy = 0.0f;
            down = bomb_fall(m, rules.flight.gravity, gx, gy);
        }
        if (!down) {
            bombs.push_back(m);
        }
    }
    world_.bombs = std::move(bombs);
    for (FlakGun& g : world_.flak.guns) {
        g.since_fired_s += static_cast<float>(others_ticks) * kTickSeconds;
    }
}

// Rounds, bombs and flashes whose tick the time shown has reached: caught up to it, then flying.
void ClientSync::release_shots(const Rules& rules) {
    std::vector<Shot> still;
    for (const Shot& s : waiting_) {
        if (s.at > shown_) {
            still.push_back(s);
            continue;
        }
        const std::uint32_t late = shown_ - s.at;
        if (s.kind == Shot::Kind::Bomb) {
            Bomb m = s.bomb;
            bool down = false;
            for (std::uint32_t k = 0; k < late && !down; ++k) {
                float gx = 0.0f;
                float gy = 0.0f;
                down = bomb_fall(m, rules.flight.gravity, gx, gy);
            }
            if (!down) {
                world_.bombs.push_back(m);
            }
        } else if (s.kind == Shot::Kind::Round) {
            Round r = s.round;
            const float ahead = static_cast<float>(late) * kTickSeconds;
            r.x += r.vx * ahead;
            r.y += r.vy * ahead;
            r.z += r.vz * ahead;
            r.life_s -= ahead;
            if (r.life_s > 0.0f && r.z > 0.0f) {
                world_.rounds.push_back(r);
            }
        } else if (s.gun < world_.flak.guns.size()) {
            // A flash: unless the gun has fired since.
            float& since = world_.flak.guns[s.gun].since_fired_s;
            since = std::min(since, static_cast<float>(late) * kTickSeconds);
        }
    }
    waiting_ = std::move(still);
}

void ClientSync::show_others() {
    for (std::size_t i = 0; i < history_.size(); ++i) {
        const auto& h = history_[i];
        if (static_cast<int>(i) == you_ || h.empty()) {
            continue;
        }
        // The snapshots either side of the time shown.
        const auto after =
            std::find_if(h.begin(), h.end(), [this](const auto& e) { return e.first > shown_; });
        if (after == h.begin()) {
            world_.bodies[i] = after->second; // new since: shown as it first came
        } else if (after == h.end()) {
            world_.bodies[i] = h.back().second; // none newer: held where it was last
        } else {
            const auto& [t0, b0] = *(after - 1);
            const auto& [t1, b1] = *after;
            const float t = static_cast<float>(shown_ - t0) / static_cast<float>(t1 - t0);
            world_.bodies[i] = body_between(b0, b1, t);
        }
    }
}

Inputs ClientSync::tick(const InputCommand& cmd, const Rules& rules) {
    // Your plane flies on now, ahead of the host.
    ++seq_;
    Slot& slot = ring_[seq_ % kRing];
    slot.seq = seq_;
    slot.cmd = cmd;
    fly_own(cmd, rules, true);
    slot.after = world_.bodies[static_cast<std::size_t>(you_)];

    // The time shown moves on a tick, kept kBehindTicks behind the newest snapshot: catching up
    // when it has fallen behind, waiting when it has run ahead, and jumping after a long gap.
    const std::uint32_t was = shown_;
    if (newest_ != 0) {
        const std::uint32_t target = newest_ > kBehindTicks ? newest_ - kBehindTicks : 0;
        if (shown_ == 0 || shown_ + 2 * kBehindTicks < target) {
            shown_ = target;
        } else if (shown_ + 2 < target) {
            shown_ += 2;
        } else if (shown_ <= target + 2) {
            ++shown_;
        }
        shown_ = std::min(shown_, newest_);
    }
    // Everything in the air moves on with it (yours a tick), then what's come due joins it.
    move_shots(rules, was == 0 ? 0 : shown_ - was);
    release_shots(rules);
    // The events of the ticks shown.
    world_.events.clear();
    while (!events_.empty() && events_.front().tick <= shown_) {
        const auto& e = events_.front().events;
        world_.events.insert(world_.events.end(), e.begin(), e.end());
        events_.pop_front();
    }
    show_others();
    world_.tick = shown_;

    // A correction's last few ticks.
    if (ease_left_ > 0) {
        const float keep = static_cast<float>(ease_left_ - 1) / static_cast<float>(ease_left_);
        ease_x_ *= keep;
        ease_y_ *= keep;
        ease_z_ *= keep;
        --ease_left_;
    }

    // Your last few commands, against a lost one.
    Inputs in;
    in.seen = newest_;
    const std::uint32_t n = std::min<std::uint32_t>(seq_, static_cast<std::uint32_t>(kMaxInputs));
    in.first = seq_ - n + 1;
    for (std::uint32_t q = in.first; q <= seq_; ++q) {
        in.commands.push_back(ring_[q % kRing].cmd);
    }
    return in;
}

std::uint32_t ClientSync::ended(int body) const noexcept {
    return body >= 0 && static_cast<std::size_t>(body) < ended_.size()
               ? ended_[static_cast<std::size_t>(body)]
               : 0;
}

Body ClientSync::drawn_own() const noexcept {
    Body b = world_.bodies[static_cast<std::size_t>(you_)];
    // Down, it's where it lies: eased, it could be drawn over the ground on the tick it hit, and
    // leave no crash site (hit_the_ground, core/wreck_site.hpp).
    if (b.outcome != Outcome::Flying) {
        return b;
    }
    b.x += ease_x_;
    b.y += ease_y_;
    b.z += ease_z_;
    return b;
}

World ClientSync::aim_world(const Rules& rules) const {
    constexpr float kToRad = std::numbers::pi_v<float> / 180.0f;
    World w = world_;
    const std::uint32_t now = newest_ + ahead(); // your plane's time, in the host's ticks
    for (std::size_t i = 0; i < history_.size() && i < w.bodies.size(); ++i) {
        const auto& h = history_[i];
        if (static_cast<int>(i) == you_ || h.empty()) {
            continue;
        }
        const auto& [t1, b1] = h.back();
        if (!in_the_fight(b1)) {
            w.bodies[i] = b1; // out as soon as the host has it out, not kBehindTicks later
            continue;
        }
        float turn = 0.0f; // degrees a tick, as between its last two snapshots
        if (h.size() >= 2) {
            const auto& [t0, b0] = h[h.size() - 2];
            if (t1 > t0 && in_the_fight(b0)) {
                turn = std::remainder(b1.heading_deg - b0.heading_deg, 360.0f) /
                       static_cast<float>(t1 - t0);
            }
        }
        // Flown on as core/flight.cpp moves a plane, with its speed, pitch and climb held.
        Body b = b1;
        const FlightParams& flight = plane_of(rules, b).flight;
        const float pitch = b.pitch_deg * kToRad;
        const float climb = b.sinking ? b.climb_u_s : b.speed_u_s * std::sin(pitch);
        const std::uint32_t ticks = std::min(now > t1 ? now - t1 : 0u, kAimAheadTicks);
        for (std::uint32_t k = 0; k < ticks; ++k) {
            b.heading_deg = wrap_heading(b.heading_deg + turn);
            const float heading = b.heading_deg * kToRad;
            const float across = b.speed_u_s * std::cos(pitch) * kTickSeconds;
            b.x += std::sin(heading) * across;
            b.y += std::cos(heading) * across;
            const float rise =
                climb * flight.height_share * (climb > 0.0f ? ceiling_fade(b.z, flight) : 1.0f);
            b.z = std::min(b.z + rise * kTickSeconds, flight.ceiling_u);
        }
        w.bodies[i] = b;
    }
    return w;
}

} // namespace wof
