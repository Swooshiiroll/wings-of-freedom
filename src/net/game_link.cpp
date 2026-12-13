#include "net/game_link.hpp"

#include <utility>

#include "core/seats.hpp"

namespace wof::net {

// --- The host -----------------------------------------------------------------------------------

bool HostLink::open(const HostOptions& options, const GameStart& start) {
    start_ = start;
    HostOptions o = options;
    o.max_players = static_cast<int>(start.fits.size());
    if (!host_.open(o)) {
        return false;
    }
    sync_ = HostSync(o.max_players);
    names_.assign(start.fits.size(), std::string());
    names_[0] = options.name;
    news_.clear();
    return true;
}

void HostLink::close() {
    host_.close();
}

void HostLink::send_roster() {
    const std::vector<std::uint8_t> roster = encode(Roster{names_});
    host_.broadcast(Channel::Session, roster, true);
}

void HostLink::service(World& w, const Rules& rules) {
    for (HostEvent& e : host_.service()) {
        const auto seat = static_cast<std::size_t>(e.seat);
        switch (e.kind) {
        case HostEvent::Kind::Joined: {
            join_seat(w, e.seat);
            sync_.reset_seat(e.seat);
            if (seat < names_.size()) {
                names_[seat] = e.info.name;
            }
            // The battle's setup as it stands, and the guns on the ground.
            GameStart g = start_;
            g.occupied = 0;
            for (std::size_t s = 0; s < w.seats.size(); ++s) {
                if (w.seats[s].state != SeatState::Empty) {
                    g.occupied |= 1u << s;
                }
            }
            host_.send(e.seat, Channel::Session, encode(g), true);
            host_.send(e.seat, Channel::Events, encode(flak_news(w.flak)), true);
            send_roster();
            news_.push_back(e.info.name + " JOINED");
            break;
        }
        case HostEvent::Kind::Left:
            leave_seat(w, rules, e.seat);
            if (seat < names_.size()) {
                names_[seat].clear();
            }
            send_roster();
            news_.push_back(e.info.name + (e.timed_out ? " LOST CONTACT" : " LEFT"));
            break;
        case HostEvent::Kind::Inputs:
            sync_.inputs(e.seat, e.inputs);
            break;
        case HostEvent::Kind::Data: {
            Request r;
            if (decode(e.data, r) && r == Request::TakeOff) {
                request_take_off(w, e.seat);
            }
            break;
        }
        }
    }
}

std::vector<InputCommand> HostLink::commands(const InputCommand& own) {
    return sync_.commands(own);
}

void HostLink::stepped(const World& w, float snapshot_hz) {
    sync_.stepped(w);
    if (!w.events.empty()) {
        host_.broadcast(Channel::Events, encode(HostSync::events(w)), true);
    }
    if (const auto f = sync_.flak(w)) {
        host_.broadcast(Channel::Events, encode(*f), true);
    }
    if (HostSync::snapshot_tick(w.tick, snapshot_hz)) {
        for (std::size_t s = 1; s < names_.size(); ++s) {
            if (!names_[s].empty()) {
                host_.send(static_cast<int>(s), Channel::Fast,
                           encode(sync_.snapshot(w, static_cast<int>(s))), false);
            }
        }
    }
}

std::vector<std::string> HostLink::take_news() {
    return std::exchange(news_, {});
}

// --- A player's game ----------------------------------------------------------------------------

bool JoinLink::join(const Address& to, const Player& me, std::string version, std::string password,
                    std::uint32_t timeout_ms) {
    started_ = false;
    seat_ = 0;
    names_.clear();
    version_ = version;
    return client_.join(to, me, std::move(version), std::move(password), timeout_ms);
}

void JoinLink::leave() {
    client_.leave();
    started_ = false;
}

std::vector<JoinNews> JoinLink::service(const Rules& rules) {
    std::vector<JoinNews> out;
    for (ClientEvent& e : client_.service()) {
        switch (e.kind) {
        case ClientEvent::Kind::Welcomed: {
            seat_ = e.welcome.seat;
            JoinNews n;
            n.kind = JoinNews::Kind::Welcomed;
            n.tuning = std::move(e.welcome.tuning);
            n.seat = seat_;
            out.push_back(std::move(n));
            break;
        }
        case ClientEvent::Kind::Refused: {
            JoinNews n;
            n.kind = JoinNews::Kind::Refused;
            n.text = refuse_text(e.refuse, version_);
            out.push_back(std::move(n));
            break;
        }
        case ClientEvent::Kind::Lost: {
            JoinNews n;
            n.kind = JoinNews::Kind::Lost;
            n.text = e.lost == LostReason::Closed    ? "THE HOST CLOSED THE GAME"
                     : e.lost == LostReason::Removed ? "THE HOST SENT YOU AWAY"
                                                     : "LOST CONTACT WITH THE HOST";
            out.push_back(std::move(n));
            started_ = false;
            break;
        }
        case ClientEvent::Kind::Data: {
            const std::span<const std::uint8_t> m(e.data);
            switch (msg_kind(m)) {
            case MsgKind::GameStart: {
                JoinNews n;
                if (decode(m, n.start)) {
                    n.kind = JoinNews::Kind::Started;
                    n.seat = seat_;
                    out.push_back(std::move(n));
                }
                break;
            }
            case MsgKind::Snapshot: {
                Snapshot s;
                if (started_ && decode(m, s)) {
                    sync_.on_snapshot(s, rules);
                }
                break;
            }
            case MsgKind::Events: {
                TickEvents t;
                if (started_ && decode(m, t)) {
                    sync_.on_events(std::move(t));
                }
                break;
            }
            case MsgKind::FlakGuns: {
                FlakNews f;
                if (decode(m, f)) {
                    sync_.on_flak(f);
                }
                break;
            }
            case MsgKind::Roster: {
                Roster r;
                if (decode(m, r)) {
                    names_ = std::move(r.names);
                }
                break;
            }
            default:
                break; // a kind a newer host sends: ignored
            }
            break;
        }
        }
    }
    return out;
}

void JoinLink::start(const GameStart& g, const Rules& rules) {
    // The flak came before the setup: keep it across the start.
    const FlakNews flak = flak_news(sync_.world().flak);
    sync_.start(g, seat_, rules);
    sync_.on_flak(flak);
    started_ = true;
}

void JoinLink::tick(const InputCommand& cmd, const Rules& rules) {
    if (!started_) {
        return;
    }
    const Inputs in = sync_.tick(cmd, rules);
    client_.send(Channel::Fast, encode(in), false);
}

void JoinLink::request(Request r) {
    client_.send(Channel::Session, encode(r), true);
}

} // namespace wof::net
