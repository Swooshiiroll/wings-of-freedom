#include "core/coop_saves.hpp"

#include <charconv>
#include <string>

#include "core/rules_page.hpp"
#include "core/text.hpp"

namespace wof {
namespace {

// A whole number from 0 up, or false.
bool read_count(std::string_view v, int& out) noexcept {
    int n = 0;
    const auto [end, err] = std::from_chars(v.data(), v.data() + v.size(), n);
    if (err != std::errc{} || end != v.data() + v.size() || n < 0) {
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
    int line = 0;
    std::string_view left = text;
    while (!left.empty()) {
        ++line;
        const auto nl = left.find('\n');
        const std::string_view raw = left.substr(0, nl);
        left = nl == std::string_view::npos ? std::string_view{} : left.substr(nl + 1);
        const auto hash = raw.find('#');
        const std::string_view body =
            trim(hash == std::string_view::npos ? raw : raw.substr(0, hash));
        if (body.empty()) {
            continue;
        }
        const auto eq = body.find('=');
        const std::string_view key = eq == std::string_view::npos ? body : trim(body.substr(0, eq));
        const std::string_view value =
            eq == std::string_view::npos ? std::string_view{} : trim(body.substr(eq + 1));
        bool understood = true;
        if (eq == std::string_view::npos) {
            understood = false;
        } else if (key == "version") {
            s.stamp.version = std::string(value);
        } else if (key == "saved") {
            s.stamp.saved = std::string(value);
        } else if (key == "rules.locked") {
            understood = value == "yes" || value == "no";
            s.stamp.rules_locked = value != "no"; // (not understood: fixed, as a slot's)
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
            errors +=
                "line " + std::to_string(line) + ": " + std::string(body) + " isn't understood\n";
            ok = false;
        }
    }
    s.stamp.has_rules = true;
    return ok;
}

} // namespace wof
