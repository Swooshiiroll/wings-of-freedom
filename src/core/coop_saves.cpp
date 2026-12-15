#include "core/coop_saves.hpp"

#include <string>

#include "core/rules_page.hpp"
#include "core/text.hpp"

namespace wof {
namespace {

// A whole number from 0 up, or false.
bool read_count(std::string_view v, int& out) {
    int n = 0;
    if (!parse_int(v, n) || n < 0) {
        return false;
    }
    out = n;
    return true;
}

} // namespace

std::string to_coop_save(const CoopSave& s) {
    std::string out = "# Wings of Freedom co-op save (design/coop_saves.md).\n";
    out += "version = " + s.stamp.version + "\n";
    out += "saved = " + s.stamp.saved + "\n";
    out += rules_to_text(s.stamp.rules, "rules.");
    out += std::string("rules.locked = ") + (s.stamp.rules_locked ? "yes" : "no") + "\n";
    out += "vault = " + std::to_string(s.vault) + "\n";
    out += "best_wave = " + std::to_string(s.best_wave) + "\n";
    return out;
}

bool from_coop_save(std::string_view text, CoopSave& s, std::string& errors) {
    bool ok = true;
    bool lock_read = false;
    KeyValueLines lines(text);
    while (lines.next()) {
        const std::string_view key = lines.key();
        const std::string_view value = lines.value();
        bool understood = !lines.bad();
        if (!understood) {
            // (reported below)
        } else if (key == "version") {
            s.stamp.version = std::string(value);
        } else if (key == "saved") {
            s.stamp.saved = std::string(value);
        } else if (key == "rules.locked") {
            understood = value == "yes" || value == "no";
            s.stamp.rules_locked = value != "no"; // (not understood: fixed, as a slot's)
            lock_read = true;
        } else if (key.starts_with("rules.")) {
            understood = rule_from_text(key.substr(6), value, s.stamp.rules);
        } else if (key == "vault") {
            understood = read_count(value, s.vault);
        } else if (key == "best_wave") {
            understood = read_count(value, s.best_wave);
        } else {
            understood = false;
        }
        if (!understood) {
            report_line(errors, lines.line(),
                        std::string(key) + (lines.bad() ? "" : " = " + std::string(value)) +
                            " isn't understood");
            ok = false;
        }
    }
    if (!lock_read) {
        s.stamp.rules_locked = true; // no lock line: fixed, as a slot's (fails closed)
    }
    s.stamp.has_rules = true;
    return ok;
}

} // namespace wof
