// Wings of Freedom Launcher (design/launcher.md): lists the game's versions, installs the ones you
// want side by side in the game directory, shows their notes, and plays them. Drawn like the game:
// a 480 x 270 view (or larger) scaled up in whole steps, with the 8 x 8 font.
//
//   WingsOfFreedomLauncher [--window WxH] [--shot FILE.png] [--version]
//     --window WxH    developer tool: open the window at W x H
//     --shot FILE     developer tool: draw the screen with sample versions and notes, save it to
//                     FILE (PNG, 1920 x 1080 from the 480 x 270 view) and exit
//     --version       print the launcher's version and exit
//
// Keys: F11 fullscreen.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "core/launcher_ui.hpp"
#include "core/view.hpp"
#include "game/ui_draw.hpp"
#include "launcher/launcher_view.hpp"

namespace {

using namespace wof;

constexpr int kShotScale = 4; // --shot: 1920 x 1080 from 480 x 270

struct Options {
    const char* shot = nullptr;
    int window_w = 0;
    int window_h = 0;
};

// 0: carry on; 1: exit with success (--version); 2: bad arguments.
int parse_options(int argc, char** argv, Options& out) {
    for (int i = 1; i < argc; ++i) {
        const bool has_value = i + 1 < argc;
        if (std::strcmp(argv[i], "--version") == 0) {
            std::printf("Wings of Freedom Launcher %s\n", WOF_LAUNCHER_VERSION);
            return 1;
        }
        if (std::strcmp(argv[i], "--shot") == 0 && has_value) {
            out.shot = argv[++i];
        } else if (std::strcmp(argv[i], "--window") == 0 && has_value) {
            char* end = nullptr;
            out.window_w = static_cast<int>(std::strtol(argv[++i], &end, 10));
            const bool by = end != nullptr && *end == 'x';
            out.window_h = by ? static_cast<int>(std::strtol(end + 1, &end, 10)) : 0;
            if (!by || *end != '\0' || out.window_w < kBaseViewW || out.window_h < kBaseViewH) {
                std::fprintf(stderr, "--window takes WxH, at least 480x270\n");
                return 2;
            }
        } else {
            std::fprintf(stderr, "usage: WingsOfFreedomLauncher [--window WxH] [--shot FILE.png] "
                                 "[--version]\n");
            return 2;
        }
    }
    return 0;
}

// The game's app icon (assets/icon, #249) for the window and the taskbar.
void set_window_icon(SDL_Window* window, const std::string& folder) {
    SDL_Surface* icon = SDL_LoadPNG((folder + "icon-64.png").c_str());
    if (icon == nullptr) {
        SDL_Log("no window icon: %s", SDL_GetError());
        return;
    }
    for (const char* name :
         {"icon-16.png", "icon-32.png", "icon-48.png", "icon-128.png", "icon-256.png"}) {
        SDL_Surface* other = SDL_LoadPNG((folder + name).c_str());
        if (other != nullptr) {
            SDL_AddSurfaceAlternateImage(icon, other); // the icon keeps its own reference
            SDL_DestroySurface(other);
        }
    }
    if (!SDL_SetWindowIcon(window, icon)) {
        SDL_Log("window icon not set: %s", SDL_GetError());
    }
    SDL_DestroySurface(icon);
}

// The 16 x 16 icon for the header, drawn 1:1.
SDL_Texture* load_header_icon(SDL_Renderer* r, const std::string& folder) {
    SDL_Surface* s = SDL_LoadPNG((folder + "icon-16.png").c_str());
    if (s == nullptr) {
        SDL_Log("no header icon: %s", SDL_GetError());
        return nullptr;
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);
    if (t != nullptr) {
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    }
    return t;
}

// Notes wrapped to the panel, bullets hanging. (The launcher's real notes come from each
// release, cleaned of Markdown: core/notes_text.hpp.)
std::vector<std::string> wrap_notes(const std::vector<std::string>& paragraphs, int chars) {
    std::vector<std::string> out;
    for (const std::string& p : paragraphs) {
        const bool bullet = p.starts_with("- ");
        const auto width = static_cast<std::size_t>(bullet ? chars - 2 : chars);
        const std::vector<std::string> lines = game::ui::wrap(bullet ? p.substr(2) : p, width);
        for (std::size_t i = 0; i < lines.size(); ++i) {
            out.push_back((bullet ? (i == 0 ? "- " : "  ") : "") + lines[i]);
        }
        if (lines.empty()) {
            out.emplace_back();
        }
    }
    return out;
}

// The sample screen --shot draws: test builds shown, two installed, a newer one offered.
LauncherScreen sample_screen(const LauncherLayout& l) {
    LauncherScreen s;
    s.launcher_version = WOF_LAUNCHER_VERSION;
    s.show_test = true;
    s.rows = {{"v0.1.0-pre.82", true, false, true},
              {"v0.1.0-pre.81", true, true, false},
              {"v0.1.0-pre.80", true, true, false},
              {"v0.1.0-pre.79", true, false, false},
              {"v0.1.0-pre.78", true, false, false}};
    s.row = 1;
    s.update = "v0.1.0-pre.82";
    s.play = "v0.1.0-pre.81";
    s.released = "2026-12-07";
    s.notes = wrap_notes(
        {"FLY AND FIGHT (V0.1)", "",
         "The first playable build. Choose the US, Germany or the UK and fly a pre-war fighter "
         "over a 12.5-mile square of farmland.",
         "",
         "- Save slots: Campaign on the title opens a list of named saves, as many as you like, "
         "shared by every version.",
         "- The launcher: install any version beside the others, read its notes, and play it.",
         "- The ceiling is 65,000 ft: each plane climbs to its own real service ceiling.",
         "- Four new gun calibres: 23, 30, 37 and 57 mm.",
         "- The fitting screen: buy and fit a plane's parts one by one."},
        l.chars);
    return s;
}

bool save_png(SDL_Renderer* r, const char* path) {
    SDL_Surface* shot = SDL_RenderReadPixels(r, nullptr);
    if (shot == nullptr) {
        SDL_Log("reading pixels failed: %s", SDL_GetError());
        return false;
    }
    const bool ok = SDL_SavePNG(shot, path);
    if (ok) {
        SDL_Log("saved %s (%dx%d)", path, shot->w, shot->h);
    } else {
        SDL_Log("saving %s failed: %s", path, SDL_GetError());
    }
    SDL_DestroySurface(shot);
    return ok;
}

} // namespace

int main(int argc, char** argv) {
    Options opts;
    if (const int parsed = parse_options(argc, argv, opts); parsed != 0) {
        return parsed == 1 ? 0 : 2;
    }
    SDL_SetAppMetadata("Wings of Freedom Launcher", WOF_LAUNCHER_VERSION,
                       "io.github.swooshiiroll.wingsoffreedom.launcher");
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    // The window opens like the game's: the largest 480 x 270 multiple that fits the screen.
    WindowSize size{opts.window_w, opts.window_h};
    if (size.w == 0) {
        SDL_Rect usable{0, 0, 1920, 1040};
        if (!SDL_GetDisplayUsableBounds(SDL_GetPrimaryDisplay(), &usable)) {
            SDL_Log("no display bounds (%s): assuming 1080p", SDL_GetError());
        }
        size = start_window(usable.w, usable.h);
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (opts.shot != nullptr) {
        flags |= SDL_WINDOW_HIDDEN;
    }
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    if (!SDL_CreateWindowAndRenderer("Wings of Freedom Launcher", size.w, size.h, flags, &window,
                                     &renderer)) {
        SDL_Log("window/renderer failed: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    const char* base = SDL_GetBasePath();
    const std::string icons = std::string(base != nullptr ? base : "") + "assets/icon/";
    set_window_icon(window, icons);
    SDL_Texture* icon = load_header_icon(renderer, icons);

    int exit_code = 0;
    ViewFit fit{};
    SDL_Texture* view = nullptr;
    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                       e.key.scancode == SDL_SCANCODE_F11) {
                const bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
                SDL_SetWindowFullscreen(window, !full);
            }
        }
        // The view: the window's pixels over the largest whole scale (a shot: 480 x 270).
        int out_w = 0;
        int out_h = 0;
        SDL_GetRenderOutputSize(renderer, &out_w, &out_h);
        const ViewFit want = opts.shot != nullptr ? ViewFit{kShotScale, kBaseViewW, kBaseViewH}
                                                  : fit_view(out_w, out_h);
        if (view == nullptr || want.w != fit.w || want.h != fit.h) {
            if (view != nullptr) {
                SDL_DestroyTexture(view);
            }
            view = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                     want.w, want.h);
            if (view == nullptr) {
                SDL_Log("view target failed: %s", SDL_GetError());
                exit_code = 1;
                break;
            }
            SDL_SetTextureScaleMode(view, SDL_SCALEMODE_NEAREST);
        }
        fit = want;
        const LauncherScreen screen = sample_screen(launcher_layout(fit.w, fit.h));
        SDL_SetRenderTarget(renderer, view);
        launcher::draw_launcher(renderer, screen, icon, fit.w, fit.h);

        // Shown at the whole scale, the last part pixel cropped.
        SDL_Texture* out = nullptr;
        if (opts.shot != nullptr) {
            out = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                    fit.w * kShotScale, fit.h * kShotScale);
        }
        SDL_SetRenderTarget(renderer, out);
        game::ui::colour(renderer, {0, 0, 0, 255});
        SDL_RenderClear(renderer);
        const SDL_FRect dst{0.0f, 0.0f, static_cast<float>(fit.w * fit.scale),
                            static_cast<float>(fit.h * fit.scale)};
        SDL_RenderTexture(renderer, view, nullptr, &dst);
        if (opts.shot != nullptr) {
            exit_code = out != nullptr && save_png(renderer, opts.shot) ? 0 : 1;
            SDL_DestroyTexture(out);
            break;
        }
        SDL_RenderPresent(renderer);
        SDL_Delay(16);
    }
    if (view != nullptr) {
        SDL_DestroyTexture(view);
    }
    if (icon != nullptr) {
        SDL_DestroyTexture(icon);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return exit_code;
}
