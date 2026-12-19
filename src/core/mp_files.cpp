#include "core/mp_files.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <span>
#include <vector>

#include "core/fitting.hpp"
#include "core/ip_list.hpp"
#include "core/look.hpp"
#include "core/planes.hpp"
#include "core/rules_page.hpp"
#include "core/seats.hpp"
#include "core/text.hpp"
#include "core/unlocks.hpp"
#include "core/weapons.hpp"

namespace wof {

namespace {

std::string lower(std::string_view s) {
    std::string out(s);
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

bool parse_on_off(std::string_view v, bool& out) {
    if (v == "on" || v == "off") {
        out = v == "on";
        return true;
    }
    return false;
}

// Host setup's lines (`host.` keys): true if `key` is one, the value read (or reported).
bool read_host(std::string_view key, std::string_view v, LobbySettings& s, std::string& errors,
               int line) {
    bool ok = true;
    if (key.starts_with("host.rules.")) { // the game rules (#361)
        ok = rule_from_text(key.substr(11), v, s.rules);
    } else if (key == "host.enemy") {
        // Before #361, Host setup's game rows: read as their nearest rules (the spec's mapping).
        ok = false;
        for (const Nation n : kRosterNations) {
            if (v == lower(nation_name(n))) {
                ok = true;
                if (enemy_bit(n) != 0) {
                    s.rules.enemy_nations = enemy_bit(n);
                }
            }
        }
    } else if (key == "host.players") {
        int n = 0;
        ok = parse_int(v, n) && n >= 1 && n <= kMpMostPlayers;
        s.max_players = ok ? n : s.max_players;
    } else if (key == "host.friendly_fire" || key == "host.teamkill_penalty" ||
               key == "host.enemy_collisions") {
        bool on = false;
        ok = parse_on_off(v, on);
        if (ok && key == "host.friendly_fire") {
            s.rules.friendly_fire = friendly_fire_of(on);
        } else if (ok && key == "host.teamkill_penalty") {
            s.rules.penalty = penalty_of(on);
        } else if (ok) {
            s.rules.collisions = collisions_of(on);
        }
    } else if (key == "host.enemy_aim") {
        HeightRule aim = HeightRule::Forgiving;
        ok = parse_height_rule(v, aim);
        s.rules.enemy_aim = ok ? enemy_aim_of(aim) : s.rules.enemy_aim;
    } else if (key == "host.password") {
        // In hex: a password may hold a #, which starts a comment here.
        std::vector<std::uint8_t> bytes(v.size() / 2);
        ok = v.size() % 2 == 0 && v.size() / 2 <= field_max(FieldKind::Password) &&
             from_hex(v, bytes);
        std::string password(bytes.begin(), bytes.end());
        TextField f{FieldKind::Password, ""};
        ok = ok && field_type(f, password) && f.text == password;
        s.password = ok ? password : s.password;
        ok = ok || v.empty();
    } else if (key == "host.port") {
        int port = 0;
        ok = parse_int(v, port) && port >= 1 && port <= 65535;
        s.port = ok ? port : s.port;
    } else if (key == "host.ip_list") {
        ok = v == "blacklist" || v == "whitelist";
        s.whitelist = ok ? v == "whitelist" : s.whitelist;
    } else if (key == "host.ping_limit") {
        int ms = 0;
        ok = parse_int(v, ms) &&
             std::find(kPingSteps.begin(), kPingSteps.end(), ms) != kPingSteps.end();
        s.ping_limit_ms = ok ? ms : s.ping_limit_ms;
    } else {
        return false;
    }
    if (!ok) {
        report_line(errors, line, "not a usable " + std::string(key));
    }
    return true;
}

// The IP list's lines: `ban = <ip> <key hex, or -> [pilot]` and `allow = <ip> [pilot]`. The
// pilot is the rest of the line: a name may hold spaces inside it (the slot-name rules), never at
// its ends.
std::string ip_lines(const IpList& lists) {
    std::string out = "# Your IP list (Host setup): bans, and the IPs a whitelist lets in.\n";
    for (const IpEntry& b : lists.bans) {
        out += "ban = " + b.ip + " " + (b.key ? to_hex(*b.key) : std::string("-"));
        out += b.pilot.empty() ? "\n" : " " + b.pilot + "\n";
    }
    for (const IpEntry& a : lists.allowed) {
        out += "allow = " + a.ip + (a.pilot.empty() ? "\n" : " " + a.pilot + "\n");
    }
    return out;
}

// The first `n` words of a line, split at spaces, and in `rest` what follows them (its leading
// spaces skipped).
std::vector<std::string_view> words(std::string_view v, std::size_t n, std::string_view& rest) {
    std::vector<std::string_view> out;
    std::size_t i = 0;
    while (out.size() < n && i < v.size()) {
        while (i < v.size() && v[i] == ' ') {
            ++i;
        }
        const std::size_t start = i;
        while (i < v.size() && v[i] != ' ') {
            ++i;
        }
        if (i > start) {
            out.push_back(v.substr(start, i - start));
        }
    }
    while (i < v.size() && v[i] == ' ') {
        ++i;
    }
    rest = v.substr(i);
    return out;
}

// One `ban` or `allow` line into the lists (one already there is fine); false if it isn't a usable
// one.
bool read_ip_line(std::string_view key, std::string_view v, IpList& lists) {
    const bool ban = key == "ban";
    const std::size_t fixed = ban ? 2 : 1; // the IP, and a ban's key
    std::string_view rest;
    const std::vector<std::string_view> w = words(v, fixed, rest);
    if (w.size() != fixed) {
        return false;
    }
    IpEntry e;
    e.ip = std::string(w[0]);
    if (ban && w[1] != "-") {
        PublicKey k{};
        if (!from_hex(w[1], k)) {
            return false;
        }
        e.key = k;
    }
    e.pilot = std::string(rest);
    if (!ip_ok(e.ip) || (!e.pilot.empty() && check_slot_name(e.pilot, {}) != NameProblem::None)) {
        return false;
    }
    (void)add_entry(ban ? lists.bans : lists.allowed, std::move(e));
    return true;
}

// One `server` line onto the list (#388): the address, then the name (the rest of the line: a name
// may hold spaces inside it, an address has none); false if it isn't a usable one.
bool read_server_line(std::string_view v, std::vector<SavedServer>& servers) {
    std::string_view rest;
    const std::vector<std::string_view> w = words(v, 1, rest);
    if (w.size() != 1) {
        return false;
    }
    TextField address{FieldKind::Address, ""};
    const TextField name{FieldKind::Name, std::string(rest)};
    if (!field_type(address, w[0]) || address.text != w[0] || !address_ok(address.text) ||
        !field_ok(name)) {
        return false;
    }
    servers.push_back({name.text, address.text});
    return true;
}

} // namespace

std::string to_servers(const std::vector<SavedServer>& servers) {
    std::string out = "# Wings of Freedom: Join's saved servers, in their order: the address, then "
                      "the name.\n";
    for (const SavedServer& s : servers) {
        out += "server = " + s.address + " " + s.name + "\n";
    }
    return out;
}

std::vector<SavedServer> from_servers(std::string_view text, std::string& errors) {
    std::vector<SavedServer> read;
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "not key = value");
        } else if (lines.key() != "server") {
            report_line(errors, lines.line(), "unknown key " + std::string(lines.key()));
        } else if (read.size() >= kMaxServers) {
            report_line(errors, lines.line(),
                        "more than " + std::to_string(kMaxServers) + " saved servers");
        } else if (!read_server_line(lines.value(), read)) {
            report_line(errors, lines.line(), "not a usable server");
        }
    }
    return read;
}

std::string to_identity(const MpIdentity& id) {
    const LobbySettings& h = id.host;
    return "# Wings of Freedom: who you are in multiplayer. Keep the seed secret.\n"
           "name = " +
           id.name + "\nseed = " + to_hex(id.seed) +
           "\n# Host setup as you last left it (the password in hex). (The game rules are each "
           "co-op\n"
           "# save's own, design/coop_saves.md.)\n"
           "host.players = " +
           std::to_string(h.max_players) + "\nhost.password = " +
           to_hex(std::span<const std::uint8_t>(
               reinterpret_cast<const std::uint8_t*>(h.password.data()), h.password.size())) +
           "\nhost.port = " + std::to_string(h.port) +
           "\nhost.ip_list = " + (h.whitelist ? "whitelist" : "blacklist") +
           "\nhost.ping_limit = " + std::to_string(h.ping_limit_ms) +
           "\n# The last address typed on Join.\naddress = " + id.address + "\n" +
           ip_lines(id.lists);
}

bool from_identity(std::string_view text, MpIdentity& id, std::string& errors) {
    MpIdentity read;
    bool name = false;
    bool seed = false;
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "not key = value");
        } else if (read_host(lines.key(), lines.value(), read.host, errors, lines.line())) {
            // Host setup's
        } else if (lines.key() == "ban" || lines.key() == "allow") {
            if (!read_ip_line(lines.key(), lines.value(), read.lists)) {
                report_line(errors, lines.line(), "not a usable " + std::string(lines.key()));
            }
        } else if (lines.key() == "address") {
            TextField f{FieldKind::Address, ""};
            if (field_type(f, lines.value()) && f.text == lines.value()) {
                read.address = f.text;
            } else if (!lines.value().empty()) {
                report_line(errors, lines.line(), "not a usable address");
            }
        } else if (lines.key() == "name") {
            read.name = std::string(lines.value());
            name = check_slot_name(read.name, {}) == NameProblem::None;
            if (!name) {
                report_line(errors, lines.line(), "not a usable name");
            }
        } else if (lines.key() == "seed") {
            seed = from_hex(lines.value(), read.seed);
            if (!seed) {
                report_line(errors, lines.line(), "the seed isn't 64 hex digits");
            }
        } else {
            report_line(errors, lines.line(), "unknown key " + std::string(lines.key()));
        }
    }
    if (!name || !seed) {
        return false;
    }
    id = read;
    return true;
}

std::string to_mp_save(const MpSave& s) {
    return "# Wings of Freedom multiplayer save, kept by the host\npilot = " + s.pilot +
           "\nkey = " + to_hex(s.key) + "\nip = " + s.ip +
           "\nnation = " + lower(nation_name(s.nation)) + "\n" + to_slot(s.progress, s.stamp);
}

bool from_mp_save(std::string_view text, MpSave& s, std::string& errors, const Prices& prices) {
    // Its own lines are read here and blanked for from_slot, so line numbers still match.
    std::string rest;
    rest.reserve(text.size());
    std::string_view left = text;
    bool key = false;
    int line = 0;
    while (!left.empty()) {
        ++line;
        const auto nl = left.find('\n');
        const std::string_view raw = left.substr(0, nl);
        left = nl == std::string_view::npos ? std::string_view{} : left.substr(nl + 1);
        const auto hash = raw.find('#');
        const std::string_view body =
            trim(hash == std::string_view::npos ? raw : raw.substr(0, hash));
        const auto eq = body.find('=');
        const std::string_view k = eq == std::string_view::npos ? body : trim(body.substr(0, eq));
        const std::string_view v =
            eq == std::string_view::npos ? std::string_view{} : trim(body.substr(eq + 1));
        if (eq != std::string_view::npos && k == "pilot") {
            s.pilot = std::string(v);
        } else if (eq != std::string_view::npos && k == "key") {
            key = from_hex(v, s.key);
            if (!key) {
                report_line(errors, line, "the key isn't 64 hex digits");
            }
        } else if (eq != std::string_view::npos && k == "ip") {
            s.ip = std::string(v);
        } else if (eq != std::string_view::npos && k == "nation") {
            bool known = false;
            for (const Nation n : kRosterNations) {
                if (v == lower(nation_name(n))) {
                    s.nation = n;
                    known = true;
                }
            }
            if (!known) {
                report_line(errors, line, "not a nation on the roster");
            }
        } else {
            rest.append(raw);
        }
        rest.push_back('\n');
    }
    // What its progress couldn't say (a newer version's line, say) is in `errors`, and the rest is
    // kept: only a save without its key is no save.
    (void)from_slot(rest, s.progress, s.stamp, errors, prices);
    return key;
}

Banked banked_points(const std::vector<MpSave>& saves, const std::vector<int>& seat_save,
                     std::size_t seats, const int* vault) {
    Banked b;
    b.seats.assign(seats, -1);
    if (vault != nullptr) {
        b.vault = *vault;
        return b;
    }
    for (std::size_t s = 0; s < seats && s < seat_save.size(); ++s) {
        const int i = seat_save[s];
        if (i >= 0 && static_cast<std::size_t>(i) < saves.size()) {
            const MpSave& save = saves[static_cast<std::size_t>(i)];
            b.seats[s] =
                save.progress.nations[static_cast<std::size_t>(nation_slot(save.nation))].points;
        }
    }
    return b;
}

std::string mp_save_file(const PublicKey& key) {
    return to_hex(std::span<const std::uint8_t>(key.data(), 8)) + ".txt";
}

Fit save_fit(const Progress& p, Nation n) noexcept {
    const NationProgress& np = p.nations[static_cast<std::size_t>(nation_slot(n))];
    const FighterLine line = fighter_line(np.nation);
    const auto step =
        static_cast<std::size_t>(std::clamp(np.flying, 0, static_cast<int>(line.size()) - 1));
    return Fit{line[step], np.planes[step].owned ? np.planes[step].fitted : Outfit{}};
}

Look save_look(const Progress& p, Nation n) noexcept {
    const NationProgress& np = p.nations[static_cast<std::size_t>(nation_slot(n))];
    const FighterLine line = fighter_line(np.nation);
    const auto step =
        static_cast<std::size_t>(std::clamp(np.flying, 0, static_cast<int>(line.size()) - 1));
    const PlaneProgress& plane = np.planes[step];
    return has_looks(line[step]) && owns_look(plane, plane.look) ? plane.look : Look::Plain;
}

bool hangar_change(Progress& save, const Progress& wanted, const Prices& prices,
                   const WeaponParams& weapon) {
    Progress next = save;
    for (std::size_t k = 0; k < next.nations.size(); ++k) {
        NationProgress& n = next.nations[k];
        const NationProgress& w = wanted.nations[k];
        if (w.nation != n.nation) {
            return false;
        }
        const FighterLine line = fighter_line(n.nation);
        // Nothing past the line's end changes, and nothing owned is given up.
        for (std::size_t s = line.size(); s < n.planes.size(); ++s) {
            if (!(w.planes[s] == n.planes[s])) {
                return false;
            }
        }
        // The planes bought, in the line's order (cheapest first), as the Hangar buys them.
        for (std::size_t s = 0; s < line.size(); ++s) {
            const bool had = n.planes[s].owned;
            if (had && !w.planes[s].owned) {
                return false;
            }
            if (!had && w.planes[s].owned && !buy_plane(n, static_cast<int>(s), prices)) {
                return false;
            }
        }
        // Then the fits bought on each, step by step (a stacked fit after the one below it).
        for (std::size_t s = 0; s < line.size(); ++s) {
            for (int part = 0; part < kFitParts; ++part) {
                const auto i = static_cast<std::size_t>(part);
                const std::uint16_t had = n.planes[s].fits[i];
                const std::uint16_t has = w.planes[s].fits[i];
                if ((had & ~has) != 0u) {
                    return false;
                }
                for (int step = 1; step < 16; ++step) {
                    const auto bit = static_cast<std::uint16_t>(1u << static_cast<unsigned>(step));
                    if ((has & bit) == 0u || (had & bit) != 0u) {
                        continue;
                    }
                    const auto fp = static_cast<FitPart>(part);
                    const int price = fit_price(line[s], fp, step, prices, weapon);
                    if (!buy_fit(n, static_cast<int>(s), fp, step, price)) {
                        return false;
                    }
                }
            }
        }
        // The points are the host's own sums (its replay above), never the player's: a copy a
        // banking hadn't reached yet, or a price worked out a hair apart on another system, can't
        // turn a fair purchase away.
        // The choices: only what the save owns.
        if (w.flying < 0 || static_cast<std::size_t>(w.flying) >= line.size() ||
            !n.planes[static_cast<std::size_t>(w.flying)].owned) {
            return false;
        }
        n.flying = w.flying;
        for (std::size_t s = 0; s < line.size(); ++s) {
            PlaneProgress& p = n.planes[s];
            const PlaneProgress& want = w.planes[s];
            if (!(want.fitted == p.fitted) && !p.owned) {
                return false;
            }
            for (int part = 0; part < kFitParts; ++part) {
                const auto fp = static_cast<FitPart>(part);
                // An armour zone's NONE and the factory's armour are free, never bought (#315).
                const int fit = want.fitted.at(fp);
                if (!owns_fit(p, fp, fit) && !free_fit(line[s], fp, fit)) {
                    return false;
                }
            }
            if (!owns_look(p, want.look)) {
                return false;
            }
            p.fitted = want.fitted;
            p.look = want.look;
        }
    }
    save = next;
    return true;
}

Progress vault_view(Progress save, int vault) {
    for (NationProgress& n : save.nations) {
        n.points = vault;
    }
    return save;
}

bool even_vault(Progress& p) noexcept {
    int lowest = p.nations.front().points;
    for (const NationProgress& n : p.nations) {
        lowest = std::min(lowest, n.points);
    }
    bool changed = false;
    for (NationProgress& n : p.nations) {
        changed = changed || n.points != lowest;
        n.points = lowest;
    }
    return changed;
}

bool hangar_change_from_vault(Progress& save, const Progress& wanted, const Prices& prices,
                              const WeaponParams& weapon, int& vault) {
    Progress view = vault_view(save, vault);
    if (!hangar_change(view, wanted, prices, weapon)) {
        return false;
    }
    // Each tab could spend the whole vault on its own: together they mustn't.
    long long spent = 0;
    for (const NationProgress& n : view.nations) {
        spent += vault - n.points;
    }
    if (spent < 0 || spent > vault) {
        return false;
    }
    for (std::size_t k = 0; k < view.nations.size(); ++k) {
        view.nations[k].points = save.nations[k].points; // the save's own, untouched
    }
    save = view;
    vault -= static_cast<int>(spent);
    return true;
}

bool seat_save_tick(Progress& save, const World& w, int seat, int waves_cleared, int* vault) {
    const auto i = static_cast<std::size_t>(seat);
    if (seat < 0 || i >= w.seats.size() || i >= w.bodies.size()) {
        return false;
    }
    const Seat& s = w.seats[i];
    if (s.state == SeatState::Empty || s.leaving) {
        return false;
    }
    const auto flown = static_cast<PlaneId>(w.bodies[i].type);
    NationProgress& n =
        save.nations[static_cast<std::size_t>(nation_slot(plane_type(flown).nation))];
    bool changed = false;
    for (const Event& e : w.events) {
        if (e.kind == EventKind::SeatLanded && e.who == seat) {
            // Its payout (core/seats.cpp): the vault's under Banks Shared, else the save's.
            (vault != nullptr ? *vault : n.points) += static_cast<int>(std::lround(e.damage));
            changed = true;
        }
    }
    const int step = line_step(flown);
    if (s.state == SeatState::Flying && step >= 0 && has_looks(flown) &&
        !plane_type(flown).secret) {
        PlaneProgress& p = n.planes[static_cast<std::size_t>(step)];
        const PlaneProgress before = p;
        (void)note_progress(p, flown, s.score.fighters + s.score.bombers, waves_cleared);
        changed = changed || !(p == before);
    }
    return changed;
}

SaveMatch match_save(const std::vector<MpSave>& saves, std::string_view name, const PublicKey& key,
                     std::string_view ip) noexcept {
    for (std::size_t i = 0; i < saves.size(); ++i) {
        if (saves[i].key == key) {
            return {static_cast<int>(i), false};
        }
    }
    for (std::size_t i = 0; i < saves.size(); ++i) {
        if (!ip.empty() && saves[i].ip == ip && same_name(saves[i].pilot, name)) {
            return {static_cast<int>(i), true};
        }
    }
    return {};
}

bool name_refused(const std::vector<MpSave>& saves, std::string_view name, const PublicKey& key,
                  std::string_view ip) noexcept {
    const int theirs = match_save(saves, name, key, ip).index;
    for (std::size_t i = 0; i < saves.size(); ++i) {
        if (static_cast<int>(i) != theirs && same_name(saves[i].pilot, name)) {
            return true;
        }
    }
    return false;
}

int hand_save(std::vector<MpSave>& saves, int from, int to) {
    const auto n = static_cast<int>(saves.size());
    if (from < 0 || to < 0 || from >= n || to >= n || from == to) {
        return -1;
    }
    MpSave& moved = saves[static_cast<std::size_t>(from)];
    const MpSave& fresh = saves[static_cast<std::size_t>(to)];
    moved.key = fresh.key;
    moved.pilot = fresh.pilot;
    moved.ip = fresh.ip;
    saves.erase(saves.begin() + to);
    return from > to ? from - 1 : from;
}

} // namespace wof
