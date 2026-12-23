#include "net/game_link.hpp"

#include <algorithm>
#include <utility>

#include "core/bot_ai.hpp"
#include "core/seats.hpp"
#include "core/slots.hpp"

namespace wof::net {

// --- The host -----------------------------------------------------------------------------------

bool HostLink::open(const HostOptions& options, const Lobby& lobby) {
    lobby_ = lobby;
    lobby_.in_game = false;
    HostOptions o = options;
    o.max_players = static_cast<int>(lobby_.seats.size());
    if (!host_.open(o)) {
        return false;
    }
    sync_ = HostSync(o.max_players);
    start_ = GameStart{};
    names_.assign(lobby_.seats.size(), std::string());
    peers_.assign(lobby_.seats.size(), PeerInfo{});
    sent_away_.assign(lobby_.seats.size(), 0);
    flak_due_.assign(lobby_.seats.size(), false);
    waiting_.clear();
    bots_ = 0;
    left_.clear();
    benched_.assign(lobby_.seats.size(), Benched{});
    returning_.clear();
    returned_.clear();
    names_[0] = options.name;
    news_.clear();
    joined_.clear();
    wanted_.clear();
    lobby_sent_.clear();
    banked_sent_.clear();
    ping_s_ = 0.0f;
    return true;
}

namespace {

// The same pilot: their key, or their name from the same IP (as a save is found, match_save).
bool same_pilot(const PeerInfo& a, const PeerInfo& b) {
    return a.key == b.key || (!a.ip.empty() && a.ip == b.ip && same_name(a.name, b.name));
}

} // namespace

PilotMemory::Entry& PilotMemory::entry(const PeerInfo& who) {
    for (Entry& e : entries_) {
        if (same_pilot(e.who, who)) {
            return e;
        }
    }
    entries_.push_back({who, {}});
    return entries_.back();
}

void PilotMemory::mark(const PeerInfo& who, bool out, bool sos_used) {
    if (!out && !sos_used) {
        return;
    }
    Entry& e = entry(who);
    e.kept.out = e.kept.out || out;
    e.kept.sos_used = e.kept.sos_used || sos_used;
}

void PilotMemory::note(const World& w, const std::vector<PeerInfo>& peers) {
    const bool permadeath = w.match.rules.life == LifeRule::Permadeath;
    for (std::size_t s = 0; s < peers.size() && s < w.seats.size(); ++s) {
        const Seat& seat = w.seats[s];
        if (peers[s].seat < 0 || seat.leaving) {
            continue; // (a leaving pilot's plane: noted while they were in it)
        }
        // Down, or already falling.
        const bool falling =
            seat.state == SeatState::Flying && s < w.bodies.size() && w.bodies[s].damage.going_down;
        mark(peers[s], permadeath && (seat.state == SeatState::Down || falling), seat.sos_used);
    }
}

void PilotMemory::left(const World& w, const PeerInfo& who, int seat) {
    const auto s = static_cast<std::size_t>(seat);
    if (seat < 0 || s >= w.seats.size() || who.seat < 0 || w.seats[s].leaving) {
        return;
    }
    const bool in_air = w.seats[s].state == SeatState::Flying;
    mark(who, w.match.rules.life == LifeRule::Permadeath && in_air, w.seats[s].sos_used);
}

PilotMemory::Kept PilotMemory::of(const PeerInfo& who) const {
    for (const Entry& e : entries_) {
        if (same_pilot(e.who, who)) {
            return e.kept;
        }
    }
    return {};
}

bool HostLink::open(const HostOptions& options, const GameStart& start) {
    LobbySettings s;
    s.max_players = static_cast<int>(std::max<std::size_t>(1, start.fits.size()));
    s.rules = start.rules;      // the lobby's GAME RULES (#361)
    s.save_name = options.save; // its co-op save (design/coop_saves.md)
    s.password = options.password;
    s.port = options.port;
    if (!open(options, open_lobby(s, options.name,
                                  start.fits.empty() ? PlaneId::P12E : start.fits[0].type))) {
        return false;
    }
    start_ = start;
    lobby_start(lobby_);
    return true;
}

void HostLink::close() {
    host_.close();
    lobby_.in_game = false;
}

void HostLink::send_roster() {
    const std::vector<std::uint8_t> roster = encode(Roster{names_, bots_});
    host_.broadcast(Channel::Session, roster, true);
}

namespace {

[[nodiscard]] bool bit_of(std::uint32_t mask, std::size_t s) noexcept {
    return s < 32 && ((mask >> s) & 1u) != 0;
}

} // namespace

bool HostLink::add_bot(int seat, const std::string& name, PlaneId plane, const BotSetup& setup) {
    const auto s = static_cast<std::size_t>(seat);
    if (seat <= 0 || s >= names_.size() || peers_[s].seat >= 0 ||
        !lobby_add_bot(lobby_, seat, name, plane, setup)) {
        return false;
    }
    names_[s] = name;
    bots_ |= 1u << s;
    host_.set_bot_seats(bots_);
    send_roster();
    return true;
}

bool HostLink::change_bot(int seat, const BotSetup& setup, PlaneId plane) {
    return lobby_set_bot(lobby_, seat, setup, plane);
}

bool HostLink::remove_bot(int seat) {
    const auto s = static_cast<std::size_t>(seat);
    if (s >= names_.size() || !bit_of(bots_, s) || !lobby_remove_bot(lobby_, seat)) {
        return false;
    }
    names_[s].clear();
    bots_ &= ~(1u << s);
    host_.set_bot_seats(bots_);
    send_roster();
    return true;
}

void HostLink::rename_bot(int seat, const std::string& name) {
    const auto s = static_cast<std::size_t>(seat);
    if (s >= names_.size() || !bit_of(bots_, s)) {
        return;
    }
    names_[s] = name;
    if (s < lobby_.seats.size()) {
        lobby_.seats[s].name = name;
    }
    send_roster();
}

std::vector<int> HostLink::take_left() {
    return std::exchange(left_, {});
}

std::vector<int> HostLink::take_returned() {
    return std::exchange(returned_, {});
}

bool HostLink::benched(int seat) const noexcept {
    const auto s = static_cast<std::size_t>(seat);
    return seat >= 0 && s < benched_.size() && benched_[s].on;
}

BotSetup* HostLink::benched_setup(int seat) noexcept {
    return benched(seat) ? &benched_[static_cast<std::size_t>(seat)].setup : nullptr;
}

void HostLink::send_start(int seat, const World& w, bool opening) {
    // The battle's setup as it stands (who's in it now), and the guns on the ground.
    GameStart g = start_;
    g.opening = opening;
    g.occupied = 0;
    for (std::size_t s = 0; s < w.seats.size(); ++s) {
        if (w.seats[s].state != SeatState::Empty) {
            g.occupied |= 1u << s;
        }
    }
    host_.send(seat, Channel::Session, encode(g), true);
    host_.send(seat, Channel::Events, encode(flak_news(w.flak)), true);
}

void HostLink::start(const World& w, const GameStart& start) {
    start_ = start;
    sync_ = HostSync(static_cast<int>(names_.size()));
    waiting_.clear();
    memory_.clear(); // a new battle: everyone in it afresh
    // A player in a bot's seat flies this battle from its start: their bot, benched, isn't in it.
    for (Benched& b : benched_) {
        b.kept = Seat{};
        b.took_off = true;
    }
    lobby_start(lobby_);
    for (std::size_t s = 1; s < names_.size(); ++s) {
        const bool player = !names_[s].empty() && !bit_of(bots_, s); // (a bot has no game)
        flak_due_[s] = player;
        if (player) {
            send_start(static_cast<int>(s), w, start.opening);
        }
    }
}

void HostLink::end() {
    lobby_end(lobby_);
    waiting_.clear();
    // A bot due back (#361 step 3C): its lobby seat is its own already; the battle is over.
    for (const Return& r : returning_) {
        if (static_cast<std::size_t>(r.seat) < names_.size() &&
            static_cast<std::size_t>(r.seat) < lobby_.seats.size()) {
            names_[static_cast<std::size_t>(r.seat)] =
                lobby_.seats[static_cast<std::size_t>(r.seat)].name;
        }
        returned_.push_back(r.seat);
    }
    if (!returning_.empty()) {
        send_roster();
    }
    returning_.clear();
}

void HostLink::lobby_frame(float dt) {
    ping_s_ -= dt;
    if (ping_s_ <= 0.0f) {
        ping_s_ = 1.0f;
        for (std::size_t s = 1; s < lobby_.seats.size(); ++s) {
            if (lobby_.seats[s].taken && !lobby_.seats[s].bot) {
                lobby_.seats[s].ping_ms = std::max(0, host_.ping_ms(static_cast<int>(s)));
            }
        }
    }
    std::vector<std::uint8_t> now = encode(lobby_);
    if (now != lobby_sent_) {
        host_.broadcast(Channel::Session, now, true);
        lobby_sent_ = std::move(now);
    }
}

void HostLink::bank(const Banked& b) {
    std::vector<std::uint8_t> now = encode(b);
    if (now != banked_sent_) {
        host_.broadcast(Channel::Session, now, true);
        banked_sent_ = std::move(now);
    }
}

void HostLink::service(World& w, const Rules& rules) {
    if (lobby_.in_game) {
        memory_.note(w, peers_); // before anyone leaves this frame (#361)
    }
    for (HostEvent& e : host_.service()) {
        const auto seat = static_cast<std::size_t>(e.seat);
        switch (e.kind) {
        case HostEvent::Kind::Joined: {
            // Into a bot's seat (#361 step 3C: no seat was free): the bot is benched, and in a
            // battle its plane flies on off the seat until they take off.
            if (seat < benched_.size() && seat < lobby_.seats.size() && bit_of(bots_, seat)) {
                const LobbySeat& was = lobby_.seats[seat];
                Benched b{true, was.name, was.setup, was.plane};
                // Its row as it is (a return still due: as it was kept for that).
                const auto due = std::find_if(returning_.begin(), returning_.end(),
                                              [&e](const Return& r) { return r.seat == e.seat; });
                if (due != returning_.end()) {
                    b.kept = due->kept;
                    returning_.erase(due);
                } else if (lobby_.in_game && seat < w.seats.size()) {
                    b.kept = w.seats[seat];
                }
                benched_[seat] = std::move(b);
                bots_ &= ~(1u << seat);
                host_.set_bot_seats(bots_);
                if (lobby_.in_game && seat < w.seats.size()) {
                    static_cast<void>(displace_bot(w, rules, e.seat));
                }
            }
            if (seat < names_.size()) {
                names_[seat] = e.info.name;
                peers_[seat] = e.info;
                sent_away_[seat] = 0;
            }
            // The plane they'll fly: their seat's in a battle, else the host's (until the game
            // finds their save: take_joined, then a SaveUpdate and the lobby's plane).
            lobby_join(lobby_, e.seat, e.info.name,
                       seat < start_.fits.size() ? start_.fits[seat].type
                       : !lobby_.seats.empty()   ? lobby_.seats[0].plane
                                                 : PlaneId::P12E);
            sync_.reset_seat(e.seat);
            joined_.push_back(e.info);
            banked_sent_.clear(); // BANKED's figures to them too, at the next bank() (#380)
            if (lobby_.in_game) {
                // Into the battle by way of the Hangar (owner, 2026-12-13). A seat whose last
                // pilot left in the air is still theirs until their plane is down
                // (core/seats.hpp): the newcomer waits for it.
                if (w.seats[seat].state == SeatState::Empty) {
                    const PilotMemory::Kept kept = memory_.of(e.info);
                    join_seat(w, e.seat, true, kept.out, kept.sos_used);
                } else {
                    waiting_.push_back(Waiting{e.seat, false, std::nullopt});
                }
                if (seat < flak_due_.size()) {
                    flak_due_[seat] = true;
                }
                send_start(e.seat, w, false); // a late joiner: no opening
            }
            send_roster();
            news_.push_back(e.info.name + " JOINED");
            break;
        }
        case HostEvent::Kind::Left:
            std::erase_if(waiting_, [&e](const Waiting& n) { return n.seat == e.seat; });
            // What they sent or came in with that the game hasn't taken yet is theirs, not the
            // seat's next pilot's.
            std::erase_if(wanted_, [&e](const SaveWanted& sw) { return sw.seat == e.seat; });
            std::erase_if(joined_, [&e](const PeerInfo& p) { return p.seat == e.seat; });
            if (lobby_.in_game) {
                if (seat < peers_.size()) {
                    memory_.left(w, peers_[seat], e.seat); // (Permadeath: leaving in the air)
                }
                leave_seat(w, rules, e.seat);
            }
            if (seat < names_.size()) {
                names_[seat].clear();
                peers_[seat] = PeerInfo{};
            }
            lobby_leave(lobby_, e.seat);
            left_.push_back(e.seat); // (the bots copying them keep their planes, #361)
            // Out of a bot's seat (#361 step 3C): the bot is back, in the lobby at once, in a
            // battle once their plane is down (below).
            if (seat < benched_.size() && benched_[seat].on && seat < lobby_.seats.size()) {
                const Benched b = benched_[seat];
                benched_[seat] = Benched{};
                LobbySeat& l = lobby_.seats[seat];
                l = LobbySeat{true, b.name, b.plane, true, 0};
                l.bot = true;
                l.setup = b.setup;
                bots_ |= 1u << seat;
                host_.set_bot_seats(bots_);
                if (lobby_.in_game) {
                    // (Its name on the roster once it's back: their falling plane isn't it.)
                    returning_.push_back(Return{e.seat, b.kept, b.took_off});
                } else {
                    names_[seat] = b.name;
                    returned_.push_back(e.seat);
                }
            }
            send_roster();
            {
                const std::uint8_t away = seat < sent_away_.size() ? sent_away_[seat] : 0;
                news_.push_back(e.info.name + (away == 2     ? " WAS BANNED"
                                               : away == 1   ? " WAS KICKED"
                                               : e.timed_out ? " LOST CONTACT"
                                                             : " LEFT"));
                if (seat < sent_away_.size()) {
                    sent_away_[seat] = 0;
                }
            }
            break;
        case HostEvent::Kind::Inputs:
            if (!lobby_.in_game) {
                break; // the last of a battle that's over
            }
            sync_.inputs(e.seat, e.inputs);
            // Their first commands say their battle has started: the guns on the ground now, in
            // case those sent with the setup came before it (another channel) and were dropped.
            if (seat < flak_due_.size() && flak_due_[seat]) {
                flak_due_[seat] = false;
                host_.send(e.seat, Channel::Events, encode(flak_news(w.flak)), true);
            }
            break;
        case HostEvent::Kind::Data: {
            if (SaveText save; decode(e.data, MsgKind::SaveChange, save)) {
                wanted_.push_back({e.seat, std::move(save)}); // the game checks it
                break;
            }
            Request r;
            if (!decode(e.data, r)) {
                break;
            }
            // Before their seat is theirs, what they ask is kept for then.
            const auto early = std::find_if(waiting_.begin(), waiting_.end(),
                                            [&e](const Waiting& n) { return n.seat == e.seat; });
            if (r == Request::Ready || r == Request::NotReady) {
                lobby_ready(lobby_, e.seat, r == Request::Ready);
            } else if (!lobby_.in_game || seat >= w.seats.size()) {
                break; // a battle's request, with none on
            } else if (r == Request::TakeOff) {
                request_take_off(w, e.seat);
            } else if (r == Request::HangarDone) {
                if (early != waiting_.end()) {
                    early->out_early = true;
                } else {
                    leave_hangar(w, e.seat);
                }
            } else if (const auto aim = requested_aim(r)) {
                if (early != waiting_.end()) {
                    early->aim = aim;
                } else {
                    w.seats[seat].aim = *aim;
                }
            }
            break;
        }
        }
    }
    if (!lobby_.in_game) {
        return;
    }
    // Newcomers waiting for their seat's last plane to come down.
    std::erase_if(waiting_, [&](const Waiting& n) {
        const auto at = static_cast<std::size_t>(n.seat);
        if (w.seats[at].state != SeatState::Empty) {
            return false;
        }
        const PilotMemory::Kept kept =
            at < peers_.size() ? memory_.of(peers_[at]) : PilotMemory::Kept{};
        join_seat(w, n.seat, !n.out_early, kept.out, kept.sos_used);
        if (n.aim) {
            w.seats[at].aim = *n.aim;
        }
        return true;
    });
    // Bots due back (#361 step 3C), once their seat's last pilot's plane is down: as its own
    // plane flying on if they never took off, else by the Life Rule (core/bot_ai.hpp bot_back).
    bool back = false;
    std::erase_if(returning_, [&](const Return& r) {
        const auto at = static_cast<std::size_t>(r.seat);
        if (at >= w.seats.size() || w.seats[at].state != SeatState::Empty ||
            at >= lobby_.seats.size()) {
            return false;
        }
        bot_back(w, rules, r.seat, lobby_.seats[at].setup, r.kept, r.took_off);
        if (at < names_.size()) {
            names_[at] = lobby_.seats[at].name;
        }
        returned_.push_back(r.seat);
        back = true;
        return true;
    });
    if (back) {
        send_roster();
    }
}

std::vector<PeerInfo> HostLink::take_joined() {
    return std::exchange(joined_, {});
}

std::vector<HostLink::SaveWanted> HostLink::take_save_changes() {
    return std::exchange(wanted_, {});
}

void HostLink::send_save(int seat, const SaveText& save) {
    host_.send(seat, Channel::Session, encode(save, MsgKind::SaveUpdate), true);
}

void HostLink::send_fit(int seat, const Fit& fit) {
    if (seat >= 0 && static_cast<std::size_t>(seat) < start_.fits.size()) {
        start_.fits[static_cast<std::size_t>(seat)] = fit; // a newcomer's setup has it too
    }
    host_.broadcast(Channel::Session, encode(FitChange{static_cast<std::uint8_t>(seat), fit}),
                    true);
}

void HostLink::flush() {
    host_.flush();
}

std::vector<InputCommand> HostLink::commands(const InputCommand& own) {
    return sync_.commands(own);
}

void HostLink::stepped(const World& w, float snapshot_hz) {
    sync_.stepped(w);
    // A player in a bot's seat took off (#361 step 3C): if they leave now, their bot comes back by
    // the Life Rule, no longer simply carrying on.
    for (const Event& e : w.events) {
        const auto s = static_cast<std::size_t>(e.who);
        if (e.kind == EventKind::SeatTookOff && e.who >= 0 && s < benched_.size() &&
            benched_[s].on) {
            benched_[s].took_off = true;
        }
    }
    if (!w.events.empty()) {
        host_.broadcast(Channel::Events, encode(HostSync::events(w)), true);
    }
    if (const auto f = sync_.flak(w)) {
        host_.broadcast(Channel::Events, encode(*f), true);
    }
    if (HostSync::snapshot_tick(w.tick, snapshot_hz)) {
        for (std::size_t s = 1; s < names_.size(); ++s) {
            if (!names_[s].empty() && !bit_of(bots_, s)) { // (a bot has no game to send to)
                host_.send(static_cast<int>(s), Channel::Fast,
                           encode(sync_.snapshot(w, static_cast<int>(s))), false);
            }
        }
    }
}

std::vector<std::string> HostLink::take_news() {
    return std::exchange(news_, {});
}

void HostLink::remove(int seat, bool banned) {
    const auto s = static_cast<std::size_t>(seat);
    if (peer(seat) == nullptr) {
        return;
    }
    sent_away_[s] = banned ? 2 : 1;
    host_.remove(seat, banned);
}

const PeerInfo* HostLink::peer(int seat) const noexcept {
    const auto s = static_cast<std::size_t>(seat);
    return seat > 0 && s < peers_.size() && peers_[s].seat == seat ? &peers_[s] : nullptr;
}

// --- A player's game ----------------------------------------------------------------------------

bool JoinLink::join(const Address& to, const Player& me, std::string version, std::string password,
                    std::uint32_t timeout_ms) {
    started_ = false;
    between_ = false;
    seat_ = 0;
    names_.clear();
    bots_ = 0;
    banked_ = Banked{};
    held_.clear();
    lobby_ = Lobby{};
    lobby_seen_ = false;
    version_ = version;
    to_ = address_text(to);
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
            n.refuse = e.refuse.reason;
            n.host_version = e.refuse.host_version;
            out.push_back(std::move(n));
            break;
        }
        case ClientEvent::Kind::Lost: {
            JoinNews n;
            n.kind = JoinNews::Kind::Lost;
            n.text = e.lost == LostReason::Closed     ? "THE HOST CLOSED THE GAME"
                     : e.lost == LostReason::Removed  ? "THE HOST SENT YOU AWAY"
                     : e.lost == LostReason::Banned   ? "THE HOST BANNED YOU FROM THIS GAME"
                     : e.lost == LostReason::NoAnswer ? "NO GAME FOUND AT " + to_
                     : e.lost == LostReason::Unproved ? std::string("THE HOST DIDN'T PROVE ITS KEY")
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
                    between_ = false;
                    out.push_back(std::move(n));
                }
                break;
            }
            case MsgKind::Lobby: {
                Lobby l;
                if (!decode(m, l)) {
                    break;
                }
                lobby_ = std::move(l);
                lobby_seen_ = true;
                if (lobby_.in_game) {
                    break;
                }
                // No battle on. One whose setup came in this same batch ended as it came (you
                // joined as the last of them went down): it's never started here.
                const auto unstarted = std::erase_if(
                    out, [](const JoinNews& n) { return n.kind == JoinNews::Kind::Started; });
                if (started_ || unstarted > 0) {
                    // What's still on its way from it is dropped.
                    between_ = true;
                    held_.clear();
                }
                if (started_) { // the battle you're in is over
                    started_ = false;
                    JoinNews n;
                    n.kind = JoinNews::Kind::Ended;
                    n.seat = seat_;
                    out.push_back(std::move(n));
                }
                break;
            }
            case MsgKind::Snapshot:
            case MsgKind::Events:
                if (started_) {
                    take(m, rules);
                } else if (!between_ && held_.size() < kHeld) {
                    // Before the battle has started here (the setup may be in this same batch):
                    // kept for start().
                    held_.push_back(std::move(e.data));
                }
                break;
            case MsgKind::FlakGuns: {
                FlakNews f;
                if (decode(m, f)) {
                    sync_.on_flak(f);
                }
                break;
            }
            case MsgKind::SaveUpdate: {
                JoinNews n;
                if (decode(m, MsgKind::SaveUpdate, n.save)) {
                    n.kind = JoinNews::Kind::Saved;
                    n.seat = seat_;
                    out.push_back(std::move(n));
                }
                break;
            }
            case MsgKind::FitChange: {
                JoinNews n;
                if (decode(m, n.fit)) {
                    n.kind = JoinNews::Kind::Fitted;
                    n.seat = seat_;
                    out.push_back(std::move(n));
                }
                break;
            }
            case MsgKind::Roster: {
                Roster r;
                if (decode(m, r)) {
                    names_ = std::move(r.names);
                    bots_ = r.bots;
                }
                break;
            }
            case MsgKind::Banked: {
                Banked b;
                if (decode(m, b)) {
                    banked_ = std::move(b);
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

void JoinLink::take(std::span<const std::uint8_t> m, const Rules& rules) {
    if (msg_kind(m) == MsgKind::Snapshot) {
        Snapshot s;
        if (decode(m, s)) {
            sync_.on_snapshot(s, rules);
        }
    } else {
        TickEvents t;
        if (decode(m, t)) {
            sync_.on_events(std::move(t));
        }
    }
}

void JoinLink::start(const GameStart& g, const Rules& rules) {
    // The flak came before the setup: keep it across the start.
    const FlakNews flak = flak_news(sync_.world().flak);
    sync_.start(g, seat_, rules);
    sync_.on_flak(flak);
    started_ = true;
    // What came before it, in order (older snapshots than one in hand are skipped).
    for (const std::vector<std::uint8_t>& m : std::exchange(held_, {})) {
        take(m, rules);
    }
}

void JoinLink::flush() {
    client_.flush();
}

void JoinLink::tick(const InputCommand& cmd, const Rules& rules) {
    if (!started_) {
        return;
    }
    const Inputs in = sync_.tick(cmd, rules);
    client_.send(Channel::Fast, encode(in), false);
}

void JoinLink::send_save_change(const SaveText& save) {
    client_.send(Channel::Session, encode(save, MsgKind::SaveChange), true);
}

void JoinLink::request(Request r) {
    client_.send(Channel::Session, encode(r), true);
}

} // namespace wof::net
