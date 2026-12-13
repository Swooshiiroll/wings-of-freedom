#include "core/mp_files.hpp"

#include <cctype>
#include <span>

#include "core/text.hpp"

namespace wof {

std::string to_identity(const MpIdentity& id) {
    return "# Wings of Freedom: who you are in multiplayer. Keep the seed secret.\n"
           "name = " +
           id.name + "\nseed = " + to_hex(id.seed) + "\n";
}

bool from_identity(std::string_view text, MpIdentity& id, std::string& errors) {
    MpIdentity read;
    bool name = false;
    bool seed = false;
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "not key = value");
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
           "\nkey = " + to_hex(s.key) + "\nip = " + s.ip + "\n" + to_slot(s.progress, s.stamp);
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
        } else {
            rest.append(raw);
        }
        rest.push_back('\n');
    }
    const bool progress = from_slot(rest, s.progress, s.stamp, errors, prices);
    return key && progress;
}

std::string mp_save_file(const PublicKey& key) {
    return to_hex(std::span<const std::uint8_t>(key.data(), 8)) + ".txt";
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

} // namespace wof
