#include "launcher/splash.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

#include "core/launcher_splash.hpp"
#include "core/launcher_ui.hpp"
#include "core/releases.hpp"
#include "core/version.hpp"
#include "core/view.hpp"
#include "game/ui_draw.hpp"
#include "launcher/files.hpp"
#include "launcher/icon.hpp"
#include "launcher/install.hpp"
#include "launcher/proc.hpp"
#include "launcher/splash_view.hpp"

namespace wof::launcher {
namespace {

bool is_url(std::string_view s) {
    return s.starts_with("http://") || s.starts_with("https://") || s.starts_with("file://");
}

// The splash's window: small, not resizable, never fullscreen, at the whole scale the main window
// would have on this screen (its text the same size), in the middle of the screen.
struct SplashWindow {
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* view = nullptr;
    SDL_Texture* icon = nullptr;

    bool open(int text_step) {
        if (!SDL_CreateWindowAndRenderer("Wings of Freedom Launcher", kSplashW, kSplashH,
                                         SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY, &window,
                                         &renderer)) {
            SDL_Log("splash window failed: %s", SDL_GetError());
            return false;
        }
        SDL_Rect usable{0, 0, 1920, 1040};
        if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable)) {
            SDL_Log("no display bounds (%s): assuming 1080p", SDL_GetError());
        }
        const WindowSize full = start_window(usable.w, usable.h); // the main window's
        float density = SDL_GetWindowPixelDensity(window);
        if (!(density > 0.0f)) {
            density = 1.0f;
        }
        const int scale =
            launcher_view_fit(static_cast<int>(static_cast<float>(full.w) * density),
                              static_cast<int>(static_cast<float>(full.h) * density), text_step)
                .scale;
        SDL_SetWindowSize(
            window, static_cast<int>(std::ceil(static_cast<float>(kSplashW * scale) / density)),
            static_cast<int>(std::ceil(static_cast<float>(kSplashH * scale) / density)));
        SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
        const std::string icons = icon_folder();
        set_window_icon(window, icons);
        icon = load_icon(renderer, icons + "icon-32.png");
        view = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                 kSplashW, kSplashH);
        if (view == nullptr) {
            SDL_Log("splash view failed: %s", SDL_GetError());
            return false;
        }
        SDL_SetTextureScaleMode(view, SDL_SCALEMODE_NEAREST);
        SDL_ShowWindow(window);
        return true;
    }

    // The view's whole scale in the window as it is, and its corner (centred).
    [[nodiscard]] SDL_FRect placed() const {
        int w = 0;
        int h = 0;
        SDL_GetRenderOutputSize(renderer, &w, &h);
        const int scale = std::max(1, std::min(w / kSplashW, h / kSplashH));
        return {static_cast<float>((w - kSplashW * scale) / 2),
                static_cast<float>((h - kSplashH * scale) / 2),
                static_cast<float>(kSplashW * scale), static_cast<float>(kSplashH * scale)};
    }

    // A mouse event's position in view pixels.
    [[nodiscard]] SDL_FPoint mouse(const SDL_Event& e) const {
        SDL_Event c = e;
        SDL_ConvertEventToRenderCoordinates(renderer, &c);
        const float x = c.type == SDL_EVENT_MOUSE_MOTION ? c.motion.x : c.button.x;
        const float y = c.type == SDL_EVENT_MOUSE_MOTION ? c.motion.y : c.button.y;
        const SDL_FRect at = placed();
        const float scale = at.w / static_cast<float>(kSplashW);
        return {(x - at.x) / scale, (y - at.y) / scale};
    }

    void draw(const LauncherSplash& s) const {
        SDL_SetRenderTarget(renderer, view);
        draw_splash(renderer, s, icon);
        SDL_SetRenderTarget(renderer, nullptr);
        game::ui::colour(renderer, game::ui::kBackground);
        SDL_RenderClear(renderer);
        const SDL_FRect at = placed();
        SDL_RenderTexture(renderer, view, nullptr, &at);
        SDL_RenderPresent(renderer);
    }

    ~SplashWindow() {
        for (SDL_Texture* t : {view, icon}) {
            if (t != nullptr) {
                SDL_DestroyTexture(t);
            }
        }
        if (renderer != nullptr) {
            SDL_DestroyRenderer(renderer);
        }
        if (window != nullptr) {
            SDL_DestroyWindow(window);
        }
    }
};

} // namespace

bool run_splash(const SplashRun& run) {
    LauncherSplash s;
    s.version = WOF_LAUNCHER_VERSION;
    Version current;
    if (!parse_version(WOF_LAUNCHER_VERSION, current)) {
        return true;
    }
    SplashWindow win;
    if (!win.open(run.text_step)) {
        return true; // no splash: the launcher opens as it is
    }

    Release latest; // the update's asset lives in it
    LauncherUpdate update;
    std::string error;
    // GitHub's Latest release has been read: a newer launcher starts downloading. False when
    // there's none (up to date) or it can't be had: the launcher opens as it is.
    const auto offer = [&](const std::string& path) {
        std::string text;
        if (!read_file(path, text) || !parse_release(text, latest, error)) {
            SDL_Log("no launcher release to update from (%s): opening as it is", error.c_str());
            return false;
        }
        const ReleaseAsset* asset = launcher_update(latest, run.platform, current);
        Version next;
        if (asset == nullptr || !launcher_version_of(asset->name, next)) {
            SDL_Log("the launcher is up to date (GitHub's Latest is %s)", latest.tag.c_str());
            return false;
        }
        if (!update.start(run.update, *asset, run.platform, error)) {
            SDL_Log("the launcher's update didn't start (%s): opening as it is", error.c_str());
            return false;
        }
        SDL_Log("updating the launcher to %s from %s", version_text(next).c_str(),
                latest.tag.c_str());
        splash_download(s, version_text(next));
        return true;
    };

    Download check;
    bool checking = false;
    if (is_url(run.latest)) {
        if (!check.start(run.latest, run.json_part, error)) {
            SDL_Log("can't look for a launcher update (%s): opening as it is", error.c_str());
            return true;
        }
        checking = true;
        SDL_Log("looking for a launcher update: %s", run.latest.c_str());
    } else if (!offer(run.latest)) {
        return true;
    }
    const auto done_checking = [&]() {
        if (checking) {
            check.cancel();
            checking = false;
        }
        SDL_RemovePath(run.json_part.c_str());
    };

    Uint64 last = SDL_GetTicks();
    while (true) {
        bool skip = false;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED ||
                (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE)) {
                skip = splash_can_skip(s);
            } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                const SDL_FPoint p = win.mouse(e);
                splash_point(s, p.x, p.y);
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                       e.button.button == SDL_BUTTON_LEFT) {
                const SDL_FPoint p = win.mouse(e);
                skip = skip || splash_click(s, p.x, p.y);
            }
        }
        if (skip) {
            SDL_Log("the launcher's update check skipped: opening as it is");
            done_checking();
            update.cancel(); // tried again next start
            return true;
        }
        const Uint64 now = SDL_GetTicks();
        splash_tick(s, static_cast<float>(now - last) / 1000.0f);
        last = now;

        switch (s.step) {
        case SplashStep::Checking:
            if (checking) {
                const int r = check.poll();
                if (r < 0) {
                    SDL_Log("can't look for a launcher update (%s): opening as it is",
                            check.error().c_str());
                    checking = false;
                    done_checking();
                    return true;
                }
                if (r > 0) {
                    checking = false;
                    const bool found = offer(run.json_part);
                    done_checking();
                    if (!found) {
                        return true;
                    }
                }
            }
            if (s.step == SplashStep::Checking && splash_gives_up(s)) {
                SDL_Log("no answer from GitHub in %.0f s: opening as it is", kSplashCheckSeconds);
                done_checking();
                return true;
            }
            break;
        case SplashStep::Downloading:
            update.poll();
            if (update.step() == LauncherUpdate::Step::Failed) {
                SDL_Log("the launcher's update failed (%s): opening as it is",
                        update.error().c_str());
                return true;
            }
            if (update.step() == LauncherUpdate::Step::Ready) {
                splash_install(s);
            } else {
                splash_progress(s, update.progress(), update.detail());
            }
            break;
        case SplashStep::Installing:
            if (splash_install_ready(s)) {
                const std::vector<std::string> command = self_update_command(
                    run.platform, run.mode, update.download(), update.unpacked());
                if (!start_detached(command, error)) {
                    SDL_Log("the launcher's update didn't start (%s): opening as it is",
                            error.c_str());
                    return true;
                }
                SDL_Log("the launcher's update is installing: closing for it");
                return false;
            }
            break;
        }
        win.draw(s);
        SDL_Delay(16);
    }
}

} // namespace wof::launcher
