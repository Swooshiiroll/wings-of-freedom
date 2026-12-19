#include "core/launcher_state.hpp"

#include "core/text.hpp"
#include "core/version.hpp"

namespace wof {
namespace {

bool parse_flag(std::string_view value, bool& out) noexcept {
    if (value == "0" || value == "1") {
        out = value == "1";
        return true;
    }
    return false;
}

} // namespace

std::string to_launcher_state(const LauncherState& s) {
    std::string out = "# Wings of Freedom Launcher: its own choices (design/launcher.md).\n";
    out += std::string("show_stable = ") + (s.shown.stable ? "1" : "0") + "\n";
    out += std::string("show_fix = ") + (s.shown.fix ? "1" : "0") + "\n";
    out += std::string("show_test = ") + (s.shown.test ? "1" : "0") + "\n";
    out += "last_played = " + s.last_played + "\n";
    out += std::string("fullscreen = ") + (s.fullscreen ? "1" : "0") + "\n";
    out += "text_size = " + std::to_string(s.text_size) + "\n";
    return out;
}

bool from_launcher_state(std::string_view text, LauncherState& s, std::string& errors) {
    const std::size_t before = errors.size();
    KeyValueLines lines(text);
    while (lines.next()) {
        if (lines.bad()) {
            report_line(errors, lines.line(), "expected key = value");
            continue;
        }
        const std::string_view key = lines.key();
        const std::string_view value = lines.value();
        bool ok = false;
        if (key == "show_stable") {
            ok = parse_flag(value, s.shown.stable);
        } else if (key == "show_fix") {
            ok = parse_flag(value, s.shown.fix);
        } else if (key == "show_test") {
            ok = parse_flag(value, s.shown.test);
        } else if (key == "fullscreen") {
            ok = parse_flag(value, s.fullscreen);
        } else if (key == "text_size") {
            int steps = 0;
            ok = parse_int(value, steps) && steps >= -kLauncherTextSteps &&
                 steps <= kLauncherTextSteps;
            if (ok) {
                s.text_size = steps;
            }
        } else if (key == "last_played") {
            Version v;
            ok = value.empty() || parse_version(value, v); // empty: nothing played yet
            if (ok) {
                s.last_played = std::string(value);
            }
        } else {
            report_line(errors, lines.line(), "unknown key " + std::string(key));
            continue;
        }
        if (!ok) {
            report_line(errors, lines.line(), "bad value for " + std::string(key));
        }
    }
    return errors.size() == before;
}

} // namespace wof
