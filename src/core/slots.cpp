#include "core/slots.hpp"

#include <algorithm>
#include <array>
#include <cctype>

#include "core/rules_page.hpp"
#include "core/text.hpp"
#include "core/version.hpp"

namespace wof {
namespace {

char lower(char c) noexcept {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
}

// Windows' device names: a file whose name before its first dot is one of these can't be made.
constexpr std::array<std::string_view, 22> kReserved = {
    "con",  "prn",  "aux",  "nul",  "com1", "com2", "com3", "com4", "com5", "com6", "com7",
    "com8", "com9", "lpt1", "lpt2", "lpt3", "lpt4", "lpt5", "lpt6", "lpt7", "lpt8", "lpt9"};

} // namespace

std::string to_slot(const Progress& g, const SlotStamp& stamp) {
    std::string out = "# Wings of Freedom save slot (design/saves.md).\n";
    out += "version = " + stamp.version + "\n";
    out += "saved = " + stamp.saved + "\n";
    if (stamp.has_rules) {
        out += rules_to_text(stamp.rules, "rules.");
        // Fixed since the slot's first campaign run (owner, 2026-12-15).
        out += std::string("rules.locked = ") + (stamp.rules_locked ? "yes" : "no") + "\n";
    }
    out += to_progress(g);
    return out;
}

bool from_slot(std::string_view text, Progress& g, SlotStamp& stamp, std::string& errors,
               const Prices& prices) {
    // The stamp's lines are read here and blanked for from_progress, so its line numbers still
    // match the file's.
    std::string rest;
    rest.reserve(text.size());
    std::string_view left = text;
    int line = 0;
    bool ok = true;
    bool lock_seen = false; // a `rules.locked` line
    while (!left.empty()) {
        ++line;
        const auto nl = left.find('\n');
        const std::string_view raw = left.substr(0, nl);
        left = nl == std::string_view::npos ? std::string_view{} : left.substr(nl + 1);
        const auto hash = raw.find('#');
        const std::string_view body =
            trim(hash == std::string_view::npos ? raw : raw.substr(0, hash));
        const auto eq = body.find('=');
        const std::string_view key = eq == std::string_view::npos ? body : trim(body.substr(0, eq));
        const std::string_view value =
            eq == std::string_view::npos ? std::string_view{} : trim(body.substr(eq + 1));
        if (eq != std::string_view::npos && key == "version") {
            stamp.version = std::string(value);
        } else if (eq != std::string_view::npos && key == "saved") {
            stamp.saved = std::string(value);
        } else if (eq != std::string_view::npos && key.starts_with("rules.")) {
            // The game rules (#361): read here, so progress never sees them.
            stamp.has_rules = true;
            const bool lock_line = key == "rules.locked";
            lock_seen = lock_seen || lock_line;
            // (A value not understood fails closed: locked.)
            stamp.rules_locked = lock_line ? value != "no" : stamp.rules_locked;
            if (lock_line ? value != "yes" && value != "no"
                          : !rule_from_text(key.substr(6), value, stamp.rules)) {
                errors += "line " + std::to_string(line) + ": " + std::string(key) + " = " +
                          std::string(value) + " isn't understood\n";
                ok = false;
            }
        } else {
            rest.append(raw);
        }
        rest.push_back('\n');
    }
    // Rules with no lock line: written by v0.1.1-pre.18 or pre.19, before the lock; they count as
    // fixed (owner, 2026-12-15).
    if (stamp.has_rules && !lock_seen) {
        stamp.rules_locked = true;
    }
    const bool rest_ok = from_progress(rest, g, errors, prices);
    return ok && rest_ok;
}

bool slot_name_char(char c) noexcept {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' ||
           c == '-' || c == '_' || c == '\'' || c == '(' || c == ')' || c == '.' || c == '!';
}

bool same_name(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (lower(a[i]) != lower(b[i])) {
            return false;
        }
    }
    return true;
}

NameProblem check_slot_name(std::string_view name, const std::vector<std::string>& others) {
    if (name.empty()) {
        return NameProblem::Empty;
    }
    if (name.size() > kSlotNameMax) {
        return NameProblem::TooLong;
    }
    if (!std::all_of(name.begin(), name.end(), slot_name_char)) {
        return NameProblem::BadChar;
    }
    const auto edge = [](char c) { return c == ' ' || c == '.'; };
    if (edge(name.front()) || edge(name.back())) {
        return NameProblem::Edges;
    }
    const std::string_view stem = name.substr(0, name.find('.'));
    for (const std::string_view r : kReserved) {
        if (same_name(stem, r)) {
            return NameProblem::Reserved;
        }
    }
    for (const std::string& other : others) {
        if (same_name(name, other)) {
            return NameProblem::Taken;
        }
    }
    return NameProblem::None;
}

std::string_view name_problem_text(NameProblem p) noexcept {
    switch (p) {
    case NameProblem::None:
        return "";
    case NameProblem::Empty:
        return "TYPE A NAME";
    case NameProblem::TooLong:
        return "24 CHARACTERS AT MOST";
    case NameProblem::BadChar:
        return "LETTERS, DIGITS, SPACES AND - _ ' ( ) . ! ONLY";
    case NameProblem::Edges:
        return "NO SPACE OR DOT AT EITHER END";
    case NameProblem::Reserved:
        return "WINDOWS KEEPS THAT NAME FOR ITSELF";
    case NameProblem::Taken:
        return "THAT NAME IS TAKEN";
    }
    return "";
}

std::string next_slot_name(const std::vector<std::string>& existing, std::string_view base) {
    for (int n = 1;; ++n) {
        std::string name = std::string(base) + " " + std::to_string(n);
        const bool taken = std::any_of(existing.begin(), existing.end(),
                                       [&](const std::string& e) { return same_name(e, name); });
        if (!taken) {
            return name;
        }
    }
}

std::string copy_slot_name(std::string_view name) {
    constexpr std::string_view kTail = " (copy)";
    std::string base(name.substr(0, kSlotNameMax - kTail.size()));
    while (!base.empty() && (base.back() == ' ' || base.back() == '.')) {
        base.pop_back();
    }
    return base + std::string(kTail);
}

SlotOpen slot_open(std::string_view game_version, std::string_view slot_version) {
    Version game;
    Version slot;
    if (!parse_version(game_version, game)) {
        return SlotOpen::Open; // can't tell: don't stand in the way
    }
    if (!parse_version(slot_version, slot)) {
        return SlotOpen::WarnOlder; // none, or made by hand: older
    }
    if (game == slot) {
        return SlotOpen::Open;
    }
    if (game.stage == BuildStage::Dev || slot.stage == BuildStage::Dev) {
        return SlotOpen::WarnOlder; // never blocked, never newer
    }
    if (same_stable(game, slot)) {
        return SlotOpen::WarnOlder; // a stable and its fixes share saves (#386): never blocked
    }
    return compare_versions(slot, game) < 0 ? SlotOpen::WarnOlder : SlotOpen::Block;
}

namespace {

// Another build of the same stable (#386): both read, the same W.X.Y, not the same build.
bool other_build(std::string_view game_version, std::string_view slot_version, Version& game,
                 Version& slot) {
    return parse_version(game_version, game) && parse_version(slot_version, slot) &&
           same_stable(game, slot) && !(game == slot);
}

} // namespace

std::string slot_version_mark(std::string_view game_version, std::string_view slot_version) {
    switch (slot_open(game_version, slot_version)) {
    case SlotOpen::Open:
        return "";
    case SlotOpen::WarnOlder: {
        Version game;
        Version slot;
        const bool newer =
            other_build(game_version, slot_version, game, slot) && compare_versions(slot, game) > 0;
        return newer ? " newer" : " older";
    }
    case SlotOpen::Block:
        break;
    }
    return " NEWER";
}

std::string slot_warn_text(std::string_view name, std::string_view slot_version,
                           std::string_view game_version) {
    Version game;
    Version slot;
    if (other_build(game_version, slot_version, game, slot)) {
        Version stable = slot;
        stable.stage = BuildStage::Release;
        stable.number = 0;
        return std::string(name) + " was saved by v" + version_text(slot) + ", another build of v" +
               version_text(stable) + ". A backup is kept before it opens.";
    }
    const std::string by = slot_version.empty()
                               ? "an unknown version"
                               : "v" + std::string(slot_version) + ", an older version";
    return std::string(name) + " was saved by " + by + ". It will be updated to v" +
           std::string(game_version) + "; a backup of it is kept.";
}

void sort_slots(std::vector<SlotInfo>& slots) {
    std::stable_sort(slots.begin(), slots.end(), [](const SlotInfo& a, const SlotInfo& b) {
        if (a.saved != b.saved) {
            return a.saved > b.saved; // "YYYY-MM-DD HH:MM" sorts as text
        }
        std::string la(a.name);
        std::string lb(b.name);
        std::transform(la.begin(), la.end(), la.begin(), lower);
        std::transform(lb.begin(), lb.end(), lb.begin(), lower);
        return la < lb;
    });
}

} // namespace wof
