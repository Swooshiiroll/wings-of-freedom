#include "core/kill_feed.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <utility>

#include "core/ai.hpp"
#include "core/seats.hpp"
#include "core/units.hpp"
#include "core/world.hpp"

namespace wof {
namespace {

// Event::part: the LossHow, and this for a collision.
constexpr int kCollisionBit = 16;
// Event::damage, a whole number a float holds exactly: the plane lost, the other plane from here,
constexpr int kByPlane = 256;
// and how the other was lost too, one up (0: it wasn't).
constexpr int kByHow = 256 * 256;
constexpr int kPackedEnd = kByHow * (kLossHows + 1);

[[nodiscard]] bool gone(const Body& b) noexcept {
    return b.damage.going_down || b.outcome == Outcome::Crashed || b.outcome == Outcome::ShotDown ||
           b.outcome == Outcome::PilotKilled;
}

// The loss of body `who` to `by`, or to the plane it last ran into if a collision did it.
[[nodiscard]] Loss loss_to(const World& w, int who, int by, int rammed_by) {
    const Body& b = w.bodies[static_cast<std::size_t>(who)];
    Loss l;
    l.who = who;
    l.plane = static_cast<PlaneId>(b.type);
    if (b.outcome == Outcome::LeftArea) {
        return l; // flown out of the battle: its own doing, whatever hit it before
    }
    l.how = loss_how(b);
    l.collision = b.damage.rammed && rammed_by >= 0;
    l.by = l.collision ? rammed_by : by;
    if (l.by == who || l.by >= static_cast<int>(w.bodies.size())) {
        l.by = kLossNobody; // its own bomb
    }
    if (l.by >= 0) {
        l.by_plane = static_cast<PlaneId>(w.bodies[static_cast<std::size_t>(l.by)].type);
    }
    // Its tank leaked dry from the hit that sent it down (#423), a plane's or flak's.
    if (l.by != kLossNobody && l.how == LossHow::Crashed &&
        b.damage.stopped == EngineStop::OutOfFuel) {
        l.how = LossHow::Tank;
    }
    return l;
}

// Two planes that brought each other down are one loss: the enemy's, with the other's in by_how.
void join_collisions(const World& w, std::vector<Loss>& lost) {
    for (std::size_t i = 0; i < lost.size(); ++i) {
        for (std::size_t j = i + 1; j < lost.size(); ++j) {
            if (!lost[i].collision || !lost[j].collision || lost[i].by != lost[j].who ||
                lost[j].by != lost[i].who) {
                continue;
            }
            if (team_of(w, lost[i].who) != Team::Enemy) {
                std::swap(lost[i], lost[j]);
            }
            lost[i].by_how = lost[j].how;
            lost.erase(lost.begin() + static_cast<std::ptrdiff_t>(j));
            break;
        }
    }
}

[[nodiscard]] FeedPlane feed_plane(const World& w, int body, PlaneId plane, int you,
                                   std::span<const std::string> names) {
    FeedPlane p;
    p.plane = plane;
    if (const int s = seat_of(w, body); s >= 0) {
        const auto i = static_cast<std::size_t>(s);
        p.side = s == you ? FeedSide::You : FeedSide::Teammate;
        p.name =
            i < names.size() && !names[i].empty() ? names[i] : "PILOT " + std::to_string(s + 1);
        return p;
    }
    if (team_of(w, body) == Team::Escort) {
        p.side = FeedSide::Escort;
        p.name = "ESCORT";
        return p;
    }
    p.name = std::string(model_name(plane));
    return p;
}

} // namespace

LossHow loss_how(const Body& b) noexcept {
    const Damage& m = b.damage;
    const bool crashed = b.outcome == Outcome::Crashed;
    if (m.burned && (m.fall != Fall::None || crashed)) {
        return LossHow::Burned;
    }
    switch (m.fall) {
    case Fall::Engine:
        return LossHow::Engine;
    case Fall::Pilot:
        return LossHow::Pilot;
    case Fall::Wing:
        return m.spin < 0.0f ? LossHow::LeftWing : LossHow::RightWing;
    case Fall::Tail:
        return LossHow::Tail;
    case Fall::None:
        break;
    }
    // Glided into the ground: what stopped its engine.
    if (crashed) {
        switch (m.stopped) {
        case EngineStop::TankRuptured:
            return LossHow::Tank;
        case EngineStop::ShotOut:
            return LossHow::Engine;
        case EngineStop::BurnedOut:
            return LossHow::Burned;
        case EngineStop::OutOfFuel:
        case EngineStop::None:
            break;
        }
    }
    return LossHow::Crashed;
}

Event loss_event(const Loss& l, const Body& lost) noexcept {
    Event e;
    e.kind = EventKind::PlaneLost;
    e.who = l.who;
    e.by = l.by;
    e.x = lost.x;
    e.y = lost.y;
    e.z = lost.z;
    e.part = static_cast<std::int8_t>(static_cast<int>(l.how) + (l.collision ? kCollisionBit : 0));
    const int by_how = l.by_how ? static_cast<int>(*l.by_how) + 1 : 0;
    e.damage = static_cast<float>(static_cast<int>(l.plane) +
                                  kByPlane * static_cast<int>(l.by_plane) + kByHow * by_how);
    return e;
}

std::optional<Loss> loss_of(const Event& e) noexcept {
    if (e.kind != EventKind::PlaneLost || e.who < 0 || e.by < kLossFlak || e.part < 0) {
        return std::nullopt;
    }
    // (Not a number fails both comparisons.)
    if (!(e.damage >= 0.0f && e.damage < static_cast<float>(kPackedEnd)) ||
        std::floor(e.damage) != e.damage) {
        return std::nullopt;
    }
    const auto packed = static_cast<int>(e.damage);
    const int plane = packed % kByPlane;
    const int by_plane = packed / kByPlane % 256;
    const int by_how = packed / kByHow;
    const int how = e.part % kCollisionBit;
    Loss l;
    l.collision = e.part >= kCollisionBit;
    if (plane >= kPlaneTypes || by_plane >= kPlaneTypes || how >= kLossHows ||
        e.part >= 2 * kCollisionBit || (l.collision && e.by < 0) || (by_how > 0 && !l.collision)) {
        return std::nullopt;
    }
    l.who = e.who;
    l.by = e.by;
    l.how = static_cast<LossHow>(how);
    l.plane = static_cast<PlaneId>(plane);
    l.by_plane = static_cast<PlaneId>(by_plane);
    if (by_how > 0) {
        l.by_how = static_cast<LossHow>(by_how - 1);
    }
    return l;
}

void tell_losses(World& w) {
    if (!seated(w)) {
        return;
    }
    for (const Event& e : w.events) {
        if ((e.kind == EventKind::RoundHitPlane || e.kind == EventKind::BlastHitPlane) &&
            e.damage > 0.0f) {
            for (Pilot& p : w.pilots) {
                if (p.body == e.who && !p.told) {
                    p.last_hit = e.by < 0 ? kLossFlak : e.by;
                }
            }
        }
    }
    std::vector<Loss> lost;
    for (std::size_t s = 0; s < w.seats.size(); ++s) {
        Seat& seat = w.seats[s];
        const Body& b = w.bodies[s];
        if (seat.state != SeatState::Flying || seat.told || seat.leaving ||
            (!gone(b) && b.outcome != Outcome::LeftArea)) {
            continue;
        }
        seat.told = true;
        const int by = seat.sent_down_by == kNotDown ? kLossNobody : seat.sent_down_by;
        lost.push_back(loss_to(w, static_cast<int>(s), by, seat.rammed_by));
    }
    for (Pilot& p : w.pilots) {
        if (p.told || !gone(w.bodies[static_cast<std::size_t>(p.body)])) {
            continue;
        }
        p.told = true;
        int by = p.friendly ? p.last_hit : kLossNobody;
        for (const Event& e : w.events) {
            if (e.kind == EventKind::EnemyDown && e.who == p.body) {
                by = e.by;
            }
        }
        lost.push_back(loss_to(w, p.body, by, p.rammed_by));
    }
    join_collisions(w, lost);
    for (const Loss& l : lost) {
        w.events.push_back(loss_event(l, w.bodies[static_cast<std::size_t>(l.who)]));
    }
}

std::string feed_words(LossHow how, PlaneId plane) {
    switch (how) {
    case LossHow::Crashed:
        return "CRASHED";
    case LossHow::LeftWing:
        return "LEFT WING";
    case LossHow::RightWing:
        return "RIGHT WING";
    case LossHow::Tail:
        return "TAIL";
    case LossHow::Pilot:
        return "PILOT";
    case LossHow::Engine:
        return plane_type(plane).engines > 1 ? "ENGINES" : "ENGINE";
    case LossHow::Tank:
        return "FUEL TANK";
    case LossHow::Burned:
        return "BURNED DOWN";
    }
    return "";
}

FeedRow feed_row(const Loss& l, const World& w, int you, std::span<const std::string> names) {
    FeedRow row;
    row.lost = feed_plane(w, l.who, l.plane, you, names);
    row.lost.lost = l.how;
    if (l.by >= 0) {
        row.kind = l.collision ? FeedKind::Collision : FeedKind::Kill;
        row.by = feed_plane(w, l.by, l.by_plane, you, names);
        row.by.lost = l.by_how;
    } else {
        row.kind = l.by == kLossFlak ? FeedKind::Flak : FeedKind::Crash;
    }
    return row;
}

void KillFeed::add(FeedRow row) {
    row.left_s = kFeedRowS;
    rows_.insert(rows_.begin(), std::move(row));
    if (rows_.size() > static_cast<std::size_t>(kFeedRows)) {
        rows_.resize(static_cast<std::size_t>(kFeedRows));
    }
    ++version_;
}

void KillFeed::tick(float dt) noexcept {
    for (FeedRow& r : rows_) {
        r.left_s -= dt;
    }
    if (std::erase_if(rows_, [](const FeedRow& r) { return r.left_s <= 0.0f; }) > 0) {
        ++version_;
    }
}

void KillFeed::clear() noexcept {
    if (!rows_.empty()) {
        rows_.clear();
        ++version_;
    }
}

std::vector<FeedRow> feed_sample(int n) {
    using enum LossHow;
    const auto foe = [](PlaneId p, LossHow how) {
        return FeedPlane{std::string(model_name(p)), FeedSide::Enemy, p, how};
    };
    const FeedPlane you{"SWOOSH", FeedSide::You, PlaneId::P51D, std::nullopt};
    const FeedPlane osprey{"OSPREY", FeedSide::Teammate, PlaneId::Spitfire9, std::nullopt};
    const FeedPlane robin{"ROBIN", FeedSide::Teammate, PlaneId::P47D, std::nullopt};
    const auto lost = [](FeedPlane p, LossHow how) {
        p.lost = how;
        return p;
    };
    const auto flown = [](FeedPlane p) {
        p.lost.reset();
        return p;
    };
    switch (n) {
    case 1:
        return {{FeedKind::Collision, robin, foe(PlaneId::Bf109G6, LeftWing)},
                {FeedKind::Kill, flown(foe(PlaneId::Fw190A8, Crashed)), lost(robin, Tail)},
                {FeedKind::Kill, you, foe(PlaneId::Fw190A8, Pilot)}};
    case 2:
        return {{FeedKind::Crash, {}, lost(you, Crashed)},
                {FeedKind::Flak, {}, lost(osprey, Engine)},
                {FeedKind::Kill, robin, foe(PlaneId::Bf109F4, Burned)}};
    case 3:
        return {{FeedKind::Kill, osprey, lost(robin, RightWing)},
                {FeedKind::Kill,
                 {"ESCORT", FeedSide::Escort, PlaneId::P38F, std::nullopt},
                 foe(PlaneId::Fw190D9, Tank)},
                {FeedKind::Kill, you, foe(PlaneId::Bf110C, Engine)}};
    case 4: {
        const std::string longest(16, 'W');
        const FeedPlane a{longest, FeedSide::You, PlaneId::P38F, std::nullopt};
        const FeedPlane b{longest, FeedSide::Teammate, PlaneId::P38F, Burned};
        return {{FeedKind::Collision, a, b}, {FeedKind::Flak, {}, b}, {FeedKind::Kill, a, b}};
    }
    default:
        return {};
    }
}

void PointsSum::reset(int points) noexcept {
    shown_ = points;
    added_ = 0;
    left_s_ = 0.0f;
}

void PointsSum::tick(int points, float dt) noexcept {
    const int known = shown_ + added_;
    if (points < known) {
        reset(points);
        return;
    }
    if (points > known) {
        added_ += points - known;
        left_s_ = kPointsSumS;
        return;
    }
    if (added_ > 0) {
        left_s_ -= dt;
        if (left_s_ <= 0.0f) {
            reset(points);
        }
    }
}

std::string PointsSum::text() const {
    std::string out = grouped(static_cast<float>(shown_), 1);
    if (added_ > 0) {
        out += " + " + grouped(static_cast<float>(added_), 1);
    }
    return out;
}

} // namespace wof
