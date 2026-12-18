#pragma once

#include <compare>
#include <cstdint>
#include <string>
#include <string_view>

namespace wof {

// A build's version, as its release tag gives it (design/saves.md, Versions; design/launcher.md):
// `0.1.0` (a stable release), `0.1.0-1` (a stable's first fix, #386), `0.1.0-pre.72` (a test
// build; `0.1.0-pre` is pre.1), `0.1.0-alpha.3` (the first test builds), and `0.1.0-dev` (a build
// that was never released: local and pull request test builds). A leading `v` is allowed. Pure:
// shared by the game's save stamps and the launcher's version list.

// Fix comes after Release, so a stable's fixes follow it: 0.1.0 < 0.1.0-1 < 0.1.0-2 < 0.1.1-pre.1.
enum class BuildStage : std::uint8_t { Alpha, Pre, Dev, Release, Fix };

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    BuildStage stage = BuildStage::Release;
    int number = 0; // alpha.N, pre.N or the fix's N; 0 otherwise

    friend constexpr bool operator==(const Version&, const Version&) = default;
};

// False for anything else (the version is left as it was).
[[nodiscard]] bool parse_version(std::string_view text, Version& out) noexcept;
// Without a leading `v`: "0.1.0-pre.72", "0.1.0-1".
[[nodiscard]] std::string version_text(const Version& v);

// Older first: by major, minor and patch, then alpha < pre < dev < release < fix, then the number.
[[nodiscard]] std::strong_ordering compare_versions(const Version& a, const Version& b) noexcept;

// The three release types (#386, design/launcher.md, The version list): STABLE `vW.X.Y`, FIX
// `vW.X.Y-Z` (fixes and small changes to a stable) and TEST (`-pre.N`: feature work). A dev build
// is never released; it counts as TEST.
enum class ReleaseType : std::uint8_t { Stable, Fix, Test };

[[nodiscard]] constexpr ReleaseType release_type(const Version& v) noexcept {
    switch (v.stage) {
    case BuildStage::Release:
        return ReleaseType::Stable;
    case BuildStage::Fix:
        return ReleaseType::Fix;
    case BuildStage::Alpha:
    case BuildStage::Pre:
    case BuildStage::Dev:
        break;
    }
    return ReleaseType::Test;
}

// "STABLE", "FIX" or "TEST": the launcher's marks.
[[nodiscard]] std::string_view release_type_name(ReleaseType t) noexcept;

// Two builds of the same stable: the same W.X.Y, each the stable itself or one of its fixes. They
// share saves, with a warning and a backup (#386, design/saves.md).
[[nodiscard]] constexpr bool same_stable(const Version& a, const Version& b) noexcept {
    const auto stable_or_fix = [](const Version& v) {
        return v.stage == BuildStage::Release || v.stage == BuildStage::Fix;
    };
    return a.major == b.major && a.minor == b.minor && a.patch == b.patch && stable_or_fix(a) &&
           stable_or_fix(b);
}

// Whether two builds, by their version text, can play multiplayer together: the same build, or
// two builds of the same stable (owner, #386: v0.1.0, v0.1.0-1 and v0.1.0-2 join each other). The
// network protocol is checked apart, so a fix that changes it still can't join.
[[nodiscard]] bool play_together(std::string_view a, std::string_view b) noexcept;

} // namespace wof
