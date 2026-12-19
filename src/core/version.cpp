#include "core/version.hpp"

#include <charconv>
#include <system_error>

namespace wof {
namespace {

// A whole number of digits only (no sign), at most 9 of them.
bool read_number(std::string_view s, int& out) noexcept {
    if (s.empty() || s.size() > 9) {
        return false;
    }
    for (const char c : s) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    int v = 0;
    const auto [end, ec] = std::from_chars(s.data(), s.data() + s.size(), v);
    if (ec != std::errc{} || end != s.data() + s.size()) {
        return false;
    }
    out = v;
    return true;
}

} // namespace

bool parse_version(std::string_view text, Version& out) noexcept {
    std::string_view s = text;
    if (!s.empty() && (s.front() == 'v' || s.front() == 'V')) {
        s.remove_prefix(1);
    }
    const auto dash = s.find('-');
    const std::string_view core = s.substr(0, dash);
    const std::string_view suffix =
        dash == std::string_view::npos ? std::string_view{} : s.substr(dash + 1);
    Version v;
    const auto dot1 = core.find('.');
    const auto dot2 = dot1 == std::string_view::npos ? dot1 : core.find('.', dot1 + 1);
    if (dot1 == std::string_view::npos || dot2 == std::string_view::npos ||
        !read_number(core.substr(0, dot1), v.major) ||
        !read_number(core.substr(dot1 + 1, dot2 - dot1 - 1), v.minor) ||
        !read_number(core.substr(dot2 + 1), v.patch)) {
        return false;
    }
    if (dash != std::string_view::npos && read_number(suffix, v.number)) {
        // Digits alone: a stable's fix, from 1 (#386). `0.1.0-1`, never `-0` or `-01`: a tag is
        // also matched as text, so it has one spelling.
        if (v.number < 1 || suffix.front() == '0') {
            return false;
        }
        v.stage = BuildStage::Fix;
    } else if (dash != std::string_view::npos) {
        const auto dot = suffix.find('.');
        const std::string_view name = suffix.substr(0, dot);
        const std::string_view num =
            dot == std::string_view::npos ? std::string_view{} : suffix.substr(dot + 1);
        if (name == "pre") {
            v.stage = BuildStage::Pre;
        } else if (name == "alpha") {
            v.stage = BuildStage::Alpha;
        } else if (name == "dev" && dot == std::string_view::npos) {
            v.stage = BuildStage::Dev;
        } else {
            return false;
        }
        if (v.stage != BuildStage::Dev) {
            // `0.1.0-pre` was the first test build: pre.1.
            v.number = 1;
            if (dot != std::string_view::npos && (!read_number(num, v.number) || v.number < 1)) {
                return false;
            }
        }
    }
    out = v;
    return true;
}

std::string version_text(const Version& v) {
    std::string out =
        std::to_string(v.major) + "." + std::to_string(v.minor) + "." + std::to_string(v.patch);
    switch (v.stage) {
    case BuildStage::Alpha:
        out += "-alpha." + std::to_string(v.number);
        break;
    case BuildStage::Pre:
        out += "-pre." + std::to_string(v.number);
        break;
    case BuildStage::Dev:
        out += "-dev";
        break;
    case BuildStage::Release:
        break;
    case BuildStage::Fix:
        out += "-" + std::to_string(v.number);
        break;
    }
    return out;
}

bool play_together(std::string_view a, std::string_view b) noexcept {
    if (a == b) {
        return true;
    }
    Version va;
    Version vb;
    return parse_version(a, va) && parse_version(b, vb) && same_stable(va, vb);
}

std::string_view release_type_name(ReleaseType t) noexcept {
    switch (t) {
    case ReleaseType::Stable:
        return "STABLE";
    case ReleaseType::Fix:
        return "FIX";
    case ReleaseType::Test:
        break;
    }
    return "TEST";
}

std::strong_ordering compare_versions(const Version& a, const Version& b) noexcept {
    if (const auto c = a.major <=> b.major; c != 0) {
        return c;
    }
    if (const auto c = a.minor <=> b.minor; c != 0) {
        return c;
    }
    if (const auto c = a.patch <=> b.patch; c != 0) {
        return c;
    }
    if (const auto c = static_cast<int>(a.stage) <=> static_cast<int>(b.stage); c != 0) {
        return c;
    }
    return a.number <=> b.number;
}

} // namespace wof
