#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/lobby.hpp"
#include "core/net_play.hpp"
#include "core/net_sync.hpp"
#include "core/world.hpp"
#include "net/session.hpp"

namespace wof::net {

// A multiplayer game over the network (design/multiplayer.md, The network): the host's session and
// its world's sync together, and a player's. The game calls these each frame and tick; they carry
// the messages between core/net_play and the session.

// --- The host -----------------------------------------------------------------------------------

// Who has been out for good (shot down, or left in the air, under Permadeath) or has spent their
// own SOS (Once per Player) in this battle (#361, owner): leaving and joining again doesn't undo
// either. A pilot is known by their key, or by their name from the same IP, as saves are
// (core/mp_files.hpp match_save); a new player in that seat has their own.
class PilotMemory {
  public:
    struct Kept {
        bool out = false;
        bool sos_used = false;
    };
    void clear() noexcept { entries_.clear(); }
    // What the battle shows now, of the seats with a player (`peers` by seat; seat -1: none). A
    // seat whose pilot is leaving is skipped: its plane is theirs, not a newcomer's.
    void note(const World& w, const std::vector<PeerInfo>& peers);
    // Pilot `who` leaves seat `seat` now: under Permadeath, leaving in the air is out (owner).
    void left(const World& w, const PeerInfo& who, int seat);
    [[nodiscard]] Kept of(const PeerInfo& who) const;

  private:
    struct Entry {
        PeerInfo who;
        Kept kept{};
    };
    Entry& entry(const PeerInfo& who);
    void mark(const PeerInfo& who, bool out, bool sos_used);
    std::vector<Entry> entries_;
};

class HostLink {
  public:
    // Opens the game in its lobby (design/multiplayer.md, The lobby): `lobby` has a seat for each
    // player (its settings' most players), the host in seat 0. Players join it there.
    bool open(const HostOptions& options, const Lobby& lobby);
    // Quick co-op (--host): the game opens with its battle under way. `start` is the battle's
    // setup (its fits one a seat; seat 0 is the host's), and the world it describes is already
    // seated (start_seats).
    bool open(const HostOptions& options, const GameStart& start);
    void close();
    [[nodiscard]] bool is_open() const noexcept { return host_.is_open(); }
    [[nodiscard]] std::uint16_t port() const noexcept { return host_.port(); }

    // The battle starts (the countdown ran out, or the host's Start): everyone in the lobby gets
    // its setup. `start.occupied` is who's in it; the world is seated to match (start_seats).
    void start(const World& w, const GameStart& start);
    // The battle is over: back to the lobby, nobody Ready, and everyone told.
    void end();
    [[nodiscard]] bool in_game() const noexcept { return lobby_.in_game; }
    // The lobby: the host's own Ready and the countdown are the game's to set.
    [[nodiscard]] Lobby& lobby() noexcept { return lobby_; }
    [[nodiscard]] const Lobby& lobby() const noexcept { return lobby_; }
    // Each frame: the lobby to everyone when it has changed, and its pings once a second.
    void lobby_frame(float dt);
    // Each frame: the players' table's BANKED (#380; core/mp_files.hpp banked_points), to everyone
    // when it has changed or a player has joined.
    void bank(const Banked& b);

    // Before the tick (each frame, in the lobby): players joining (into their seat, or in a
    // battle straight into it), leaving or gone silent (their plane goes down, core/seats.hpp),
    // their commands and requests. `w` is the battle's, untouched in the lobby.
    void service(World& w, const Rules& rules);
    // This tick's commands for step(), by seat: the host's own in seat 0.
    [[nodiscard]] std::vector<InputCommand> commands(const InputCommand& own);
    // After the tick: its events to everyone, the flak when it changes, and snapshots
    // `snapshot_hz` times a second.
    void stepped(const World& w, float snapshot_hz);

    // Each seat's pilot (the host's first; "" for an empty seat; a bot's callsign).
    [[nodiscard]] const std::vector<std::string>& names() const noexcept { return names_; }

    // The host's bots (#361 step 3; design/bots_and_rules.md, Filling a seat), the lobby's alone
    // (owner): one into free seat `seat` (named `name`, flying `plane`, set up as `setup`),
    // changed, or taken out. The lobby, the roster and the session (no player is put in a bot's
    // seat) follow. False if the seat isn't free, or not a bot's, or a battle is on.
    bool add_bot(int seat, const std::string& name, PlaneId plane, const BotSetup& setup);
    bool change_bot(int seat, const BotSetup& setup, PlaneId plane);
    bool remove_bot(int seat);
    // A bot's new callsign, at any time (a player came in with its name, owner).
    void rename_bot(int seat, const std::string& name);
    // The bots' seats, a bit each.
    [[nodiscard]] std::uint32_t bots() const noexcept { return bots_; }
    // The seats players left since the last call (the bots copying them keep their planes).
    [[nodiscard]] std::vector<int> take_left();
    // A player with no free seat takes a random bot's (#361 step 3C): the bot is benched, its
    // callsign and setup kept, and in a battle its plane flies on off the seat (core/bot_ai.hpp
    // displace_bot) until they take off. When they leave it's back: in the lobby at once, in a
    // battle once their plane is down (bot_back). The seats whose bot came back since the last
    // call, for the game (its plane, its save state).
    [[nodiscard]] std::vector<int> take_returned();
    // Whether seat `seat`'s player sits in a bot's seat (its bot benched); and that bot's setup,
    // for the game to keep (a player it copies leaving), or null.
    [[nodiscard]] bool benched(int seat) const noexcept;
    [[nodiscard]] BotSetup* benched_setup(int seat) noexcept;

    // Multiplayer saves (#338, PR 6b): who came in since the last call (the game finds their save,
    // core/mp_files.hpp), the Hangar changes players sent, and the host's answers.
    [[nodiscard]] std::vector<PeerInfo> take_joined();
    struct SaveWanted {
        int seat = 0;
        SaveText save;
    };
    [[nodiscard]] std::vector<SaveWanted> take_save_changes();
    void send_save(int seat, const SaveText& save);
    // A seat's plane for its next take-off, to every player's game.
    void send_fit(int seat, const Fit& fit);
    [[nodiscard]] int ping_ms(int seat) const noexcept { return host_.ping_ms(seat); }
    // The host's powers (#338 PR 7): a pilot sent away, kicked or (`banned`) banned; keeping them
    // out after is the game's (HostOptions::admit). They leave as any player does, and the news
    // says which. And who a seat's player is (their key and IP, for a ban or SAVE); none for an
    // empty seat or the host's own.
    void remove(int seat, bool banned);
    [[nodiscard]] const PeerInfo* peer(int seat) const noexcept;
    // What happened since the last call, for the message strip: "WREN JOINED".
    [[nodiscard]] std::vector<std::string> take_news();
    // Sends what the tick queued now, rather than at the next service().
    void flush();

  private:
    void send_roster();
    // The battle's setup as it stands, to a player coming into it: `opening` for one in it from
    // its start (the co-op opening), never for a late joiner.
    void send_start(int seat, const World& w, bool opening);

    Host host_;
    HostSync sync_{1};
    GameStart start_;
    Lobby lobby_;
    std::vector<std::uint8_t> lobby_sent_;  // the lobby as last sent
    std::vector<std::uint8_t> banked_sent_; // BANKED's figures as last sent (#380)
    float ping_s_ = 0.0f;                   // until the pings are next read
    std::vector<std::string> names_;
    std::uint32_t bots_ = 0; // the bots' seats (#361 step 3)
    std::vector<int> left_;  // seats players left, for take_left
    // A bot whose seat a player took (step 3C), by seat: its callsign, setup and plane; in a
    // battle, its seat as they came (its scoreboard row, and at base or down) and whether they've
    // taken off since (if not, it simply carries on when they leave, owner).
    struct Benched {
        bool on = false;
        std::string name;
        BotSetup setup{};
        PlaneId plane = PlaneId::P12E;
        Seat kept{};
        bool took_off = false;
    };
    std::vector<Benched> benched_;
    // In a battle: a bot due back once its seat's last plane is down.
    struct Return {
        int seat = 0;
        Seat kept{};
        bool took_off = false;
    };
    std::vector<Return> returning_;
    std::vector<int> returned_;           // for take_returned
    std::vector<PeerInfo> peers_;         // by seat, as they joined (seat -1: none)
    std::vector<std::uint8_t> sent_away_; // by seat: 1 kicked, 2 banned, until they've left
    std::vector<std::string> news_;
    std::vector<PeerInfo> joined_;
    std::vector<SaveWanted> wanted_;
    std::vector<bool> flak_due_; // by seat: the guns to send with their first commands
    // A newcomer whose seat's last plane is still coming down, and what they've asked for since:
    // kept until the seat is theirs, as join_seat starts it afresh (#440).
    struct Waiting {
        int seat = 0;
        bool out_early = false;        // already out of the Hangar
        std::optional<HeightRule> aim; // their Aiming Tolerance, sent once as they join
    };
    std::vector<Waiting> waiting_;
    PilotMemory memory_; // the battle's Permadeath and Once per Player, by key (#361)
};

// --- A player's game ----------------------------------------------------------------------------

// What a player's game hears from the host, for it to act on.
struct JoinNews {
    enum class Kind : std::uint8_t {
        Welcomed, // in: `tuning` is the host's, to fly by
        Started,  // the battle's setup: apply it (add_fits), then start() (never one that a
                  // lobby in the same batch says is already over)
        Ended,    // the battle is over: the game is back in its lobby (lobby())
        Saved,    // the host's copy of your multiplayer save: `save`
        Fitted,   // a seat's plane for its next take-off: `fit` (apply it to Rules::fits)
        Refused,  // not let in: `text` says why, and `refuse` (with `host_version`) how
        Lost,     // the game is gone: `text` says why
    } kind = Kind::Welcomed;
    RefuseReason refuse = RefuseReason::Version;
    std::string host_version;
    SaveText save;
    FitChange fit;
    std::string tuning;
    int seat = 0;
    GameStart start;
    std::string text;
};

class JoinLink {
  public:
    bool join(const Address& to, const Player& me, std::string version, std::string password,
              std::uint32_t timeout_ms);
    void leave();

    // Each frame: the host's messages. Snapshots and events go to the battle once it has started.
    [[nodiscard]] std::vector<JoinNews> service(const Rules& rules);
    // The battle starts here, with the host's tuning and the setup's fits in `rules`.
    void start(const GameStart& g, const Rules& rules);
    // One tick: your command flies your plane on, and goes to the host.
    void tick(const InputCommand& cmd, const Rules& rules);
    // Asks the host for something that isn't a command.
    void request(Request r);
    // Your Hangar's changes to your multiplayer save (the host checks them, and answers Saved).
    void send_save_change(const SaveText& save);
    // Sends what the tick queued now, rather than at the next service().
    void flush();

    [[nodiscard]] bool playing() const noexcept { return started_ && client_.in(); }
    // In the game (welcomed and still connected), in its lobby or its battle.
    [[nodiscard]] bool in() const noexcept { return client_.in(); }
    // The game's lobby as the host last sent it (has_lobby: one has come).
    [[nodiscard]] const Lobby& lobby() const noexcept { return lobby_; }
    [[nodiscard]] bool has_lobby() const noexcept { return lobby_seen_; }
    [[nodiscard]] int seat() const noexcept { return seat_; }
    [[nodiscard]] const World& world() const noexcept { return sync_.world(); }
    [[nodiscard]] Body drawn_own() const noexcept { return sync_.drawn_own(); }
    [[nodiscard]] const ClientSync& sync() const noexcept { return sync_; }
    [[nodiscard]] const std::vector<std::string>& names() const noexcept { return names_; }
    // The bots' seats, from the roster (#361 step 3): a bit per seat.
    [[nodiscard]] std::uint32_t bots() const noexcept { return bots_; }
    // The players' table's BANKED, as the host last sent it (#380): none until it has.
    [[nodiscard]] const Banked& banked() const noexcept { return banked_; }
    [[nodiscard]] int ping_ms() const noexcept { return client_.ping_ms(); }

  private:
    void take(std::span<const std::uint8_t> m, const Rules& rules);
    static constexpr std::size_t kHeld = 256; // messages kept before the start, at most

    Client client_;
    ClientSync sync_;
    std::vector<std::vector<std::uint8_t>> held_;
    Lobby lobby_;
    bool lobby_seen_ = false;
    int seat_ = 0;
    bool started_ = false;
    bool between_ = false; // a battle has ended: its last messages are dropped until the next one
    std::string version_;
    std::string to_; // the address joined, as the player gave it: "192.168.1.20" or "host:47900"
    std::vector<std::string> names_;
    std::uint32_t bots_ = 0;
    Banked banked_;
};

} // namespace wof::net
