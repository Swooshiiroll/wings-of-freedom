#include "core/launcher_splash.hpp"

#include <algorithm>
#include <utility>

namespace wof {
namespace {

bool inside(const SplashBox& b, float x, float y) noexcept {
    return x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h;
}

} // namespace

bool splash_shown(InstallMode m) noexcept {
    return m != InstallMode::Portable;
}

std::string splash_status(const LauncherSplash& s) {
    switch (s.step) {
    case SplashStep::Checking:
        return "CHECKING FOR UPDATES...";
    case SplashStep::Downloading:
        return "UPDATING TO " + s.next;
    case SplashStep::Installing:
        return "INSTALLING " + s.next + "...";
    }
    return {};
}

bool splash_can_skip(const LauncherSplash& s) noexcept {
    return s.step != SplashStep::Installing;
}

bool splash_gives_up(const LauncherSplash& s) noexcept {
    return s.step == SplashStep::Checking && s.seconds >= kSplashCheckSeconds;
}

bool splash_install_ready(const LauncherSplash& s) noexcept {
    return s.step == SplashStep::Installing && s.seconds >= kSplashInstallSeconds;
}

void splash_download(LauncherSplash& s, std::string next) {
    s.step = SplashStep::Downloading;
    s.next = std::move(next);
    s.progress = 0.0f;
    s.detail.clear();
    s.seconds = 0.0f;
}

void splash_progress(LauncherSplash& s, float done, std::string detail) {
    s.progress = std::clamp(done, 0.0f, 1.0f);
    s.detail = std::move(detail);
}

void splash_install(LauncherSplash& s) {
    s.step = SplashStep::Installing;
    s.progress = 1.0f;
    s.detail.clear();
    s.seconds = 0.0f;
    s.skip_lit = false;
}

void splash_tick(LauncherSplash& s, float dt) noexcept {
    s.seconds += std::max(0.0f, dt);
}

void splash_point(LauncherSplash& s, float x, float y) noexcept {
    s.skip_lit = splash_can_skip(s) && inside(kSplashSkip, x, y);
}

bool splash_click(const LauncherSplash& s, float x, float y) noexcept {
    return splash_can_skip(s) && inside(kSplashSkip, x, y);
}

} // namespace wof
