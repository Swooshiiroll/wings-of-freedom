#pragma once

#include <compare>
#include <cstdint>
#include <string>
#include <string_view>

namespace wof {

// A build's version, as its release tag gives it (design/saves.md, Versions; design/launcher.md):
// `0.1.0` (a stable release), `0.1.0-pre.72` (a test build; `0.1.0-pre` is pre.1),
// `0.1.0-alpha.3` (the first test builds), and `0.1.0-dev` (a build that was never released: local
// and pull request test builds). A leading `v` is allowed. Pure: shared by the game's save stamps
// and the launcher's version list.

enum class BuildStage : std::uint8_t { Alpha, Pre, Dev, Release };

struct Version {
    int major = 0;
    int minor = 0;
    int patch = 0;
    BuildStage stage = BuildStage::Release;
    int number = 0; // alpha.N or pre.N; 0 otherwise

    friend constexpr bool operator==(const Version&, const Version&) = default;
};

// False for anything else (the version is left as it was).
[[nodiscard]] bool parse_version(std::string_view text, Version& out) noexcept;
// Without a leading `v`: "0.1.0-pre.72".
[[nodiscard]] std::string version_text(const Version& v);

// Older first: by major, minor and patch, then alpha < pre < dev < release, then the number.
[[nodiscard]] std::strong_ordering compare_versions(const Version& a, const Version& b) noexcept;

[[nodiscard]] constexpr bool is_test_build(const Version& v) noexcept {
    return v.stage == BuildStage::Alpha || v.stage == BuildStage::Pre;
}

} // namespace wof
