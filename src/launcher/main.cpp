// Wings of Freedom Launcher (design/launcher.md): lists the game's versions, installs the ones you
// want side by side in the game directory, shows their notes, and plays them. Drawn like the game,
// with the 8 x 8 font scaled up in whole steps: aimed at a 640 x 360 view, so its text is about
// 3/4 of the game's (core/launcher_ui.hpp, launcher_view_fit), and Ctrl + / - change it.
//
//   WingsOfFreedomLauncher [--game-dir DIR] [--releases FILE] [--latest FILE] [--all-builds]
//                          [--window WxH]
//                          [--shot FILE.png [--page PAGE]] [--list] [--install TAG]
//                          [--play TAG] [-- GAME ARGS] [--version]
//     --game-dir DIR   developer tool: keep versions, saves and logs in DIR, not the real game
//                      directory (passed on to the game)
//     --releases FILE  developer tool: read the release list from FILE (GitHub's JSON), not
//                      GitHub
//     --latest FILE    developer tool: read the launcher's own Latest release from FILE (GitHub's
//                      /releases/latest JSON), not GitHub, and update from it if installed
//     --all-builds     developer tool: list game builds from before pre.77 too
//     --window WxH     developer tool: open the window at W x H
//     --shot FILE      developer tool: draw the screen as a 1920 x 1080 window shows it, save it to
//                      FILE (PNG) and exit. Sample versions and notes, unless --game-dir or
//                      --releases is given (then those, and that launcher.txt's text size,
//                      without reading GitHub).
//     --page PAGE      with --shot and the samples: main, delete, busy, message, saves, restore;
//                      splash-check, splash-download, splash-install: the update check's splash
//     --list           print the version list (and the update on offer) and exit, no window
//     --install TAG    install a version and exit, no window
//     --play TAG       play an installed version, wait for it to close and exit, no window
//     -- GAME ARGS     developer tool: what follows goes to the game when it's played
//     --version        print the launcher's version and exit
//
// Keys: arrows and Tab move, Enter presses, Esc goes back, Page Up / Page Down scroll the notes,
// T shows test builds, F11 fullscreen, Ctrl + / Ctrl - (or Ctrl and the wheel) the text size,
// Ctrl 0 back to the window's own.

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/launcher_splash.hpp"
#include "core/launcher_state.hpp"
#include "core/launcher_ui.hpp"
#include "core/releases.hpp"
#include "core/self_update.hpp"
#include "core/slots.hpp"
#include "core/view.hpp"
#include "game/game_dir.hpp"
#include "game/ui_draw.hpp"
#include "launcher/files.hpp"
#include "launcher/install.hpp"
#include "launcher/launcher_view.hpp"
#include "launcher/play.hpp"
#include "launcher/splash_view.hpp"

namespace {

using namespace wof;
using namespace wof::launcher;

constexpr int kShotW = 1920; // --shot: drawn as a window this size shows it
constexpr int kShotH = 1080;
constexpr Uint32 kGamePollMs = 100;    // while the game runs
constexpr Uint32 kHeadlessPollMs = 50; // --list, --install, --play

constexpr std::string_view kPages[] = {"main",         "delete",          "busy",
                                       "message",      "saves",           "restore",
                                       "splash-check", "splash-download", "splash-install"};

struct Options {
    const char* shot = nullptr;
    const char* page = "main";
    const char* game_dir = nullptr;
    const char* releases = nullptr;
    const char* latest = nullptr; // the launcher's own Latest release, from a file
    const char* install = nullptr;
    const char* play = nullptr;
    std::vector<std::string> game_args; // after --
    bool all_builds = false;
    bool list = false;
    int window_w = 0;
    int window_h = 0;
};

void usage() {
    std::fprintf(stderr,
                 "usage: WingsOfFreedomLauncher [--game-dir DIR] [--releases FILE] [--all-builds] "
                 "[--window WxH] [--shot FILE.png [--page PAGE]] [--list] [--install TAG] "
                 "[--play TAG] [-- GAME ARGS] [--version]\n");
}

// 0: carry on; 1: exit with success (--version); 2: bad arguments.
int parse_options(int argc, char** argv, Options& out) {
    for (int i = 1; i < argc; ++i) {
        const bool has_value = i + 1 < argc;
        const std::string_view a = argv[i];
        if (a == "--version") {
            std::printf("Wings of Freedom Launcher %s\n", WOF_LAUNCHER_VERSION);
            return 1;
        }
        if (a == "--all-builds") {
            out.all_builds = true;
        } else if (a == "--list") {
            out.list = true;
        } else if (a == "--shot" && has_value) {
            out.shot = argv[++i];
        } else if (a == "--page" && has_value) {
            out.page = argv[++i];
            if (std::find(std::begin(kPages), std::end(kPages), out.page) == std::end(kPages)) {
                std::fprintf(stderr, "--page takes main, delete, busy, message, saves, restore, "
                                     "splash-check, splash-download or splash-install\n");
                return 2;
            }
        } else if (a == "--game-dir" && has_value) {
            out.game_dir = argv[++i];
        } else if (a == "--latest" && has_value) {
            out.latest = argv[++i];
        } else if (a == "--releases" && has_value) {
            out.releases = argv[++i];
        } else if (a == "--install" && has_value) {
            out.install = argv[++i];
        } else if (a == "--play" && has_value) {
            out.play = argv[++i];
        } else if (a == "--") {
            out.game_args.assign(argv + i + 1, argv + argc); // the rest go to the game
            break;
        } else if (a == "--window" && has_value) {
            char* end = nullptr;
            out.window_w = static_cast<int>(std::strtol(argv[++i], &end, 10));
            const bool by = end != nullptr && *end == 'x';
            out.window_h = by ? static_cast<int>(std::strtol(end + 1, &end, 10)) : 0;
            if (!by || *end != '\0' || out.window_w < kBaseViewW || out.window_h < kBaseViewH) {
                std::fprintf(stderr, "--window takes WxH, at least 480x270\n");
                return 2;
            }
        } else {
            usage();
            return 2;
        }
    }
    return 0;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; });
    return s;
}

// --- The launcher's state --------------------------------------------------------------------

struct Launcher {
    explicit Launcher(const Options& o)
        : opts(o), dir(o.game_dir != nullptr ? o.game_dir : ""), versions(dir.root() + "versions/"),
          logs(dir.root() + "logs/") {}

    Options opts;
    Platform platform = this_platform();
    game::GameDir dir;
    std::string versions;
    std::string logs;
    LauncherState state;
    bool state_file = false;       // launcher.txt was there
    std::vector<Release> releases; // newest first
    bool list_read = false;        // a list was read (GitHub's, or the copy kept from it)
    bool checking = false;         // reading GitHub's list now
    bool offline = false;          // reading it failed
    Download check;
    Install install;
    bool installing = false;
    bool install_banner = false;
    // The launcher's own update (design/launcher.md, The launcher updates itself).
    InstallMode install_mode = InstallMode::Portable; // from installed.txt beside it
    bool self_checked = false;                        // looked for one this start
    Download self_check;                              // reading GitHub's Latest release
    bool self_checking = false;
    LauncherUpdate self;
    bool updating = false;
    LauncherScreen screen;
};

std::string releases_path(const Launcher& L) {
    return L.dir.root() + "releases.json";
}

bool read_releases(Launcher& L, const std::string& path) {
    std::string text;
    std::string error;
    std::vector<Release> found;
    if (!read_file(path, text)) {
        return false;
    }
    if (!parse_releases(text, found, error)) {
        SDL_Log("%s isn't a release list: %s", path.c_str(), error.c_str());
        return false;
    }
    L.releases = std::move(found);
    L.list_read = true;
    return true;
}

void load_state(Launcher& L) {
    std::string text;
    std::string errors;
    if (read_file(L.dir.root() + "launcher.txt", text)) {
        L.state_file = true;
        if (!from_launcher_state(text, L.state, errors)) {
            SDL_Log("launcher.txt has problems (they're skipped):\n%s", errors.c_str());
        }
    }
}

void save_state(const Launcher& L) {
    write_file(L.dir.root() + "launcher.txt", to_launcher_state(L.state));
}

std::string lit_tag(const LauncherScreen& s) {
    const LauncherRow* r = launcher_lit(s);
    return r != nullptr ? r->tag : std::string{};
}

// The list again, from the releases and the version folders; `keep` stays lit if it's there.
void rebuild(Launcher& L, std::string_view keep) {
    LauncherScreen& s = L.screen;
    const std::vector<std::string> installed = installed_versions(L.versions, L.platform);
    std::vector<LauncherRow> rows;
    for (const VersionEntry& e :
         version_list(L.releases, installed, L.state.show_test, L.opts.all_builds)) {
        LauncherRow r;
        r.tag = e.tag;
        r.test = e.test;
        r.installed = e.installed;
        r.fresh = e.fresh;
        if (e.release != nullptr) {
            r.released = e.release->date;
            r.notes = e.release->notes;
            r.installable = game_download(*e.release, L.platform) != nullptr;
            if (!r.installable) {
                r.remark = L.platform == Platform::Windows ? "NO WINDOWS BUILD" : "NO LINUX BUILD";
            }
        } else {
            r.remark = L.list_read ? "NOT ON GITHUB" : "OFFLINE";
        }
        rows.push_back(std::move(r));
    }
    s.show_test = L.state.show_test;
    s.last_played = L.state.last_played;
    s.online = L.list_read && !L.checking && !L.offline;
    const Release* update =
        s.online ? update_available(L.releases, installed, L.state.show_test, L.opts.all_builds)
                 : nullptr;
    s.update = update != nullptr ? update->tag : std::string{};
    s.first_install = installed.empty();
    launcher_set_rows(s, std::move(rows), keep);
    if (L.checking) {
        s.line = "CHECKING FOR NEW VERSIONS...";
    } else if (L.offline) {
        s.line = L.list_read ? "OFFLINE: THE VERSIONS AS LAST SEEN. INSTALLING IS OFF."
                             : "OFFLINE: ONLY INSTALLED VERSIONS ARE SHOWN.";
    } else if (s.rows.empty() && !L.state.show_test) {
        s.line = "NO STABLE RELEASE YET: PRESS T TO SHOW TEST BUILDS.";
    } else if (s.rows.empty()) {
        s.line = "NO VERSIONS TO SHOW YET.";
    } else {
        s.line.clear();
    }
}

// --- Reading GitHub's list -------------------------------------------------------------------

void start_check(Launcher& L) {
    std::string error;
    if (L.check.start(kReleasesUrl, releases_path(L) + ".part", error)) {
        L.checking = true;
    } else {
        SDL_Log("no release list: %s", error.c_str());
        L.offline = true;
    }
}

// True once the check has ended (it's then in the list).
bool poll_check(Launcher& L) {
    if (!L.checking) {
        return false;
    }
    const int done = L.check.poll();
    if (done == 0) {
        return false;
    }
    L.checking = false;
    const std::string part = releases_path(L) + ".part";
    if (done > 0 && read_releases(L, part)) {
        // Kept for offline use.
        if (!SDL_RenamePath(part.c_str(), releases_path(L).c_str())) {
            SDL_Log("can't keep the release list: %s", SDL_GetError());
        }
        L.offline = false;
    } else {
        SDL_Log("offline (%s): showing the list as last seen", L.check.error().c_str());
        SDL_RemovePath(part.c_str());
        L.offline = true;
    }
    return true;
}

// --- The launcher's own update ---------------------------------------------------------------

// How the launcher was installed: installed.txt, which the installers put beside it. None
// (portable: unpacked from a zip, or a build) means it never updates itself.
InstallMode read_install_mode() {
    const char* base = SDL_GetBasePath();
    std::string text;
    if (base == nullptr || !read_file(std::string(base) + "installed.txt", text)) {
        return InstallMode::Portable;
    }
    return install_mode_of(text);
}

std::string update_folder(const Launcher& L) {
    return L.dir.root() + "launcher-update/";
}

std::string latest_path(const Launcher& L) {
    return L.dir.root() + "launcher-latest.json.part";
}

// GitHub's Latest release (the launcher's own) has been read: a newer launcher is downloaded at
// once, then installed as the launcher closes.
void offer_self_update(Launcher& L, const std::string& path) {
    std::string text;
    std::string error;
    Release latest;
    if (!read_file(path, text) || !parse_release(text, latest, error)) {
        SDL_Log("no launcher release to update from (%s)", error.c_str());
        return;
    }
    Version current;
    if (!parse_version(WOF_LAUNCHER_VERSION, current) || L.installing) {
        return;
    }
    const ReleaseAsset* asset = launcher_update(latest, L.platform, current);
    Version next;
    if (asset == nullptr || !launcher_version_of(asset->name, next)) {
        return;
    }
    if (!L.self.start(update_folder(L), *asset, L.platform, error)) {
        SDL_Log("the launcher's update didn't start (%s): it starts as it is", error.c_str());
        return;
    }
    SDL_Log("updating the launcher to %s from %s", version_text(next).c_str(), latest.tag.c_str());
    L.updating = true;
    launcher_busy(L.screen, latest.tag, "UPDATING THE LAUNCHER TO " + version_text(next));
}

// Once a start, after the game's list is read: GitHub's Latest release is read (or --latest's
// file) to see whether a newer launcher is out. Only an installed launcher looks. Anything that
// goes wrong leaves it to start as it is and try again next time.
void maybe_self_update(Launcher& L) {
    if (L.self_checked || L.install_mode == InstallMode::Portable || L.installing) {
        return;
    }
    L.self_checked = true;
    if (L.opts.latest != nullptr) {
        offer_self_update(L, L.opts.latest);
        return;
    }
    if (L.opts.releases != nullptr) {
        return; // a release list from a file: GitHub isn't read
    }
    std::string error;
    if (L.self_check.start(kLatestUrl, latest_path(L), error)) {
        L.self_checking = true;
    } else {
        SDL_Log("can't look for a launcher update: %s", error.c_str());
    }
}

void poll_self_check(Launcher& L) {
    if (!L.self_checking) {
        return;
    }
    const int done = L.self_check.poll();
    if (done == 0) {
        return;
    }
    L.self_checking = false;
    if (done > 0) {
        offer_self_update(L, latest_path(L));
    } else {
        SDL_Log("can't look for a launcher update: %s", L.self_check.error().c_str());
    }
    SDL_RemovePath(latest_path(L).c_str());
}

// True once the update is installing: the launcher then closes for it.
bool poll_self_update(Launcher& L) {
    if (!L.updating) {
        return false;
    }
    L.self.poll();
    switch (L.self.step()) {
    case LauncherUpdate::Step::Downloading:
    case LauncherUpdate::Step::Unpacking:
        launcher_progress(L.screen, L.self.progress(), L.self.detail());
        return false;
    case LauncherUpdate::Step::Ready: {
        L.updating = false;
        std::string error;
        const std::vector<std::string> command =
            self_update_command(L.platform, L.install_mode, L.self.download(), L.self.unpacked());
        if (start_detached(command, error)) {
            SDL_Log("the launcher's update is installing: closing for it");
            return true;
        }
        SDL_Log("the launcher's update didn't start (%s): it starts as it is", error.c_str());
        launcher_done(L.screen);
        return false;
    }
    case LauncherUpdate::Step::Failed:
        L.updating = false;
        SDL_Log("the launcher's update failed (%s): it starts as it is", L.self.error().c_str());
        launcher_done(L.screen);
        return false;
    }
    return false;
}

// --- What the screen asks for ----------------------------------------------------------------

const Release* find_release(const Launcher& L, std::string_view tag) {
    for (const Release& r : L.releases) {
        if (r.tag == tag) {
            return &r;
        }
    }
    return nullptr;
}

void start_install(Launcher& L, const std::string& tag, bool banner) {
    const Release* release = find_release(L, tag);
    const ReleaseAsset* asset = release != nullptr ? game_download(*release, L.platform) : nullptr;
    if (asset == nullptr) {
        launcher_message(L.screen, tag + " HAS NO DOWNLOAD FOR THIS COMPUTER.");
        return;
    }
    std::string error;
    if (!L.install.start(L.versions, tag, *asset, game_program(L.platform), error)) {
        launcher_message(L.screen, error);
        return;
    }
    L.installing = true;
    L.install_banner = banner;
    launcher_busy(L.screen, tag);
}

void poll_install(Launcher& L) {
    if (!L.installing) {
        return;
    }
    L.install.poll();
    switch (L.install.step()) {
    case Install::Step::Downloading:
    case Install::Step::Unpacking:
        launcher_progress(L.screen, L.install.progress(), L.install.detail());
        return;
    case Install::Step::Done:
        L.installing = false;
        launcher_done(L.screen);
        if (L.install_banner) {
            // The update the banner offered is now the version Play starts.
            L.state.last_played = L.install.tag();
            save_state(L);
        }
        rebuild(L, L.install.tag());
        return;
    case Install::Step::Failed:
        L.installing = false;
        launcher_done(L.screen);
        rebuild(L, L.install.tag());
        launcher_message(L.screen, L.install.error());
        return;
    }
}

void delete_version(Launcher& L, const std::string& tag) {
    Version v;
    const std::string folder = L.versions + tag;
    const std::string doomed = folder + ".delete.part"; // cleaned on the next start if cut short
    if (!parse_version(tag, v) || !SDL_RenamePath(folder.c_str(), doomed.c_str())) {
        launcher_message(L.screen, "CAN'T DELETE " + tag + ": " + upper(SDL_GetError()));
        return;
    }
    if (!remove_tree(doomed)) {
        launcher_message(L.screen, "SOME OF " + tag + " COULDN'T BE DELETED: SEE THE LOG.");
    }
    rebuild(L, tag);
}

std::vector<BackupRow> backups(const Launcher& L) {
    std::vector<SlotInfo> found = L.dir.list_backups();
    sort_slots(found); // the newest first
    std::vector<BackupRow> rows;
    for (const SlotInfo& b : found) {
        rows.push_back({b.name, b.version, b.saved, L.dir.has_slot(b.name)});
    }
    return rows;
}

// The game, with the launcher hidden until it closes (design/launcher.md, Play). `window` is
// nullptr in --play, which has none.
void play(Launcher& L, SDL_Window* window, const std::string& tag) {
    L.state.last_played = tag;
    save_state(L);
    std::vector<std::string> args;
    if (L.opts.game_dir != nullptr) {
        args = {"--game-dir", L.dir.root()};
    }
    args.insert(args.end(), L.opts.game_args.begin(), L.opts.game_args.end());
    GameRun run;
    std::string error;
    if (!run.start(L.versions + tag + "/", game_program(L.platform), args, L.logs, error)) {
        launcher_message(L.screen, "THE GAME COULDN'T START: " + upper(error));
        return;
    }
    SDL_Log("playing %s", tag.c_str());
    if (window != nullptr) {
        SDL_HideWindow(window);
    }
    int code = 0;
    for (;;) {
        SDL_Event e;
        while (window != nullptr && SDL_PollEvent(&e)) {
            // Nothing to do while the game runs.
        }
        if (run.finished(code)) {
            break;
        }
        SDL_Delay(kGamePollMs);
    }
    if (window != nullptr) {
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
    }
    SDL_Log("the game closed (code %d)", code);
    rebuild(L, tag);
    if (code != 0) {
        launcher_message(L.screen,
                         "THE GAME CLOSED UNEXPECTEDLY.\nCODE " + std::to_string(code) +
                             ": ITS LOG MAY SAY WHY.",
                         true);
    }
}

void act(Launcher& L, SDL_Window* window, const LauncherAction& a) {
    LauncherScreen& s = L.screen;
    switch (a.what) {
    case LauncherDo::None:
        return;
    case LauncherDo::ToggleTest:
        L.state.show_test = s.show_test;
        save_state(L);
        rebuild(L, lit_tag(s));
        return;
    case LauncherDo::Install:
        start_install(L, a.tag, a.banner);
        return;
    case LauncherDo::Cancel:
        if (L.updating) {
            L.self.cancel(); // it starts as it is, and tries again next time
            L.updating = false;
            launcher_done(s);
            return;
        }
        L.install.cancel();
        L.installing = false;
        launcher_done(s);
        rebuild(L, lit_tag(s));
        return;
    case LauncherDo::Delete:
        delete_version(L, a.tag);
        return;
    case LauncherDo::Play:
        play(L, window, a.tag);
        return;
    case LauncherDo::OpenSaves:
        launcher_open_saves(s, backups(L));
        return;
    case LauncherDo::Restore:
        if (L.dir.restore(a.tag)) {
            launcher_open_saves(s, backups(L));
        } else {
            launcher_message(s, "CAN'T RESTORE THE BACKUP OF " + a.tag + ": SEE THE LOG.");
        }
        return;
    case LauncherDo::OpenLogs:
        SDL_CreateDirectory(L.logs.c_str());
        if (!SDL_OpenURL(file_url(L.logs).c_str())) {
            launcher_message(s, "CAN'T OPEN THE LOGS FOLDER: " + L.logs);
        }
        return;
    }
}

// --- No window: --list, --install and --play ------------------------------------------------

// The list for the headless modes: the file given, else GitHub's (waited for), else the copy.
void read_list_now(Launcher& L) {
    if (L.opts.releases != nullptr) {
        L.offline = !read_releases(L, L.opts.releases);
        return;
    }
    read_releases(L, releases_path(L));
    start_check(L);
    while (L.checking && !poll_check(L)) {
        SDL_Delay(kHeadlessPollMs);
    }
}

int run_headless(Launcher& L) {
    read_list_now(L);
    rebuild(L, {});
    const LauncherScreen& s = L.screen;
    if (L.opts.list) {
        std::printf("%s\n", L.offline ? "offline" : "online");
        for (const LauncherRow& r : s.rows) {
            std::printf("%-16s %-4s %-9s %s\n", r.tag.c_str(), r.test ? "test" : "",
                        r.installed ? "installed"
                        : r.fresh   ? "new"
                                    : "",
                        r.remark.c_str());
        }
        if (launcher_banner_shown(s)) {
            std::printf("update: %s\n", s.update.c_str());
        }
        if (!s.line.empty()) {
            std::printf("%s\n", s.line.c_str());
        }
        return 0;
    }
    // --install and --play go through what the window's buttons do; a message is a failure.
    if (L.opts.play != nullptr) {
        const std::string tag = L.opts.play;
        play(L, nullptr, tag);
        if (s.mode == LauncherMode::Message) {
            std::fprintf(stderr, "%s\n", s.message.c_str());
            return 1;
        }
        std::printf("played %s; its output is in %slatest.txt\n", tag.c_str(), L.logs.c_str());
        return 0;
    }
    const std::string tag = L.opts.install;
    start_install(L, tag, false);
    Uint64 said = 0;
    while (L.installing) {
        poll_install(L);
        if (SDL_GetTicks() - said >= 1000) {
            said = SDL_GetTicks();
            std::printf("%s\n", s.busy_detail.c_str());
            std::fflush(stdout);
        }
        SDL_Delay(kHeadlessPollMs);
    }
    if (s.mode == LauncherMode::Message) {
        std::fprintf(stderr, "%s\n", s.message.c_str());
        return 1;
    }
    std::printf("installed %s in %s%s\n", tag.c_str(), L.versions.c_str(), tag.c_str());
    return 0;
}

// --- The window ------------------------------------------------------------------------------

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

// One of the app icon's PNGs (icon-16.png for the header, icon-32.png for the splash), drawn 1:1.
SDL_Texture* load_icon(SDL_Renderer* r, const std::string& file) {
    SDL_Surface* s = SDL_LoadPNG(file.c_str());
    if (s == nullptr) {
        SDL_Log("no icon %s: %s", file.c_str(), SDL_GetError());
        return nullptr;
    }
    SDL_Texture* t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);
    if (t != nullptr) {
        SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    }
    return t;
}

// The sample screen --shot draws without real data: test builds shown, two installed, a newer
// one offered; --page opens a dialog or the Saves page over it.
void sample_screen(LauncherScreen& s, std::string_view page) {
    s.launcher_version = WOF_LAUNCHER_VERSION;
    s.show_test = true;
    s.online = true;
    s.last_played = "v0.1.0-pre.81";
    s.update = "v0.1.0-pre.82";
    const auto row = [](const char* tag, bool installed, bool fresh, const char* notes) {
        LauncherRow r;
        r.tag = tag;
        r.test = true;
        r.installed = installed;
        r.fresh = fresh;
        r.installable = true;
        r.released = "2026-12-07";
        r.notes = notes;
        return r;
    };
    constexpr const char* kNotes =
        "### Fly and fight (v0.1)\n\n"
        "The first playable build. Choose the US, Germany or the UK and fly a pre-war fighter "
        "over a 12.5-mile square of farmland.\n\n"
        "- **Save slots:** Campaign on the title opens a list of named saves, as many as you "
        "like, shared by every version.\n"
        "- **The launcher:** install any version beside the others, read its notes, and play "
        "it.\n"
        "- The ceiling is 65,000 ft: each plane climbs to its own real service ceiling.\n"
        "- Four new gun calibres: 23, 30, 37 and 57 mm.\n"
        "- The fitting screen: buy and fit a plane's parts one by one.\n";
    launcher_set_rows(
        s,
        {row("v0.1.0-pre.82", false, true, kNotes), row("v0.1.0-pre.81", true, false, kNotes),
         row("v0.1.0-pre.80", true, false, kNotes), row("v0.1.0-pre.79", false, false, kNotes),
         row("v0.1.0-pre.78", false, false, kNotes)},
        {});
    const std::vector<BackupRow> backups = {
        {"Battle of Britain", "0.1.0-pre.80", "2026-12-07 14:32", true},
        {"Campaign 2", "0.1.0-pre.79", "2026-12-06 21:05", true},
        {"Old test", "0.1.0-pre.78", "2026-12-05 18:40", false}};
    if (page == "delete") {
        s.focus = LauncherFocus::Buttons;
        s.button = kLauncherDelete;
        launcher_key(s, LauncherKey::Enter);
    } else if (page == "busy") {
        launcher_busy(s, "v0.1.0-pre.82");
        launcher_progress(s, 0.42f, "DOWNLOADING 0.8 OF 1.8 MB");
    } else if (page == "message") {
        launcher_message(s, "THE GAME CLOSED UNEXPECTEDLY.\nCODE 3: ITS LOG MAY SAY WHY.", true);
    } else if (page == "saves" || page == "restore") {
        launcher_open_saves(s, backups);
        if (page == "restore") {
            launcher_key(s, LauncherKey::Enter);
        }
    }
}

std::optional<LauncherKey> key_of(const SDL_KeyboardEvent& k) {
    const bool repeat = k.repeat;
    switch (k.scancode) {
    case SDL_SCANCODE_UP:
        return LauncherKey::Up;
    case SDL_SCANCODE_DOWN:
        return LauncherKey::Down;
    case SDL_SCANCODE_LEFT:
        return LauncherKey::Left;
    case SDL_SCANCODE_RIGHT:
        return LauncherKey::Right;
    case SDL_SCANCODE_PAGEUP:
        return LauncherKey::PageUp;
    case SDL_SCANCODE_PAGEDOWN:
        return LauncherKey::PageDown;
    default:
        break;
    }
    if (repeat) {
        return std::nullopt; // only moving repeats
    }
    switch (k.scancode) {
    case SDL_SCANCODE_TAB:
        return (k.mod & SDL_KMOD_SHIFT) != 0 ? LauncherKey::BackTab : LauncherKey::Tab;
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
        return LauncherKey::Enter;
    case SDL_SCANCODE_ESCAPE:
        return LauncherKey::Back;
    case SDL_SCANCODE_T:
        return LauncherKey::ToggleTest;
    default:
        return std::nullopt;
    }
}

// A mouse event's position in view pixels (the view is shown at fit.scale from the corner).
SDL_FPoint mouse_view(SDL_Renderer* r, const SDL_Event& e, const ViewFit& fit) {
    SDL_Event c = e;
    SDL_ConvertEventToRenderCoordinates(r, &c);
    float x = c.button.x;
    float y = c.button.y;
    if (c.type == SDL_EVENT_MOUSE_MOTION) {
        x = c.motion.x;
        y = c.motion.y;
    } else if (c.type == SDL_EVENT_MOUSE_WHEEL) {
        x = c.wheel.mouse_x;
        y = c.wheel.mouse_y;
    }
    const auto scale = static_cast<float>(std::max(1, fit.scale));
    return {x / scale, y / scale};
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

// --shot with a splash page: the update check's splash from a sample, at the scale a 1080p
// screen gives it.
int shoot_splash(const Options& opts) {
    LauncherSplash s;
    s.version = WOF_LAUNCHER_VERSION;
    const std::string_view page = opts.page;
    if (page == "splash-check") {
        s.seconds = 0.5f; // the block partway along
    } else {
        splash_download(s, "1.0.2");
        splash_progress(s, 0.4f, "1.2 OF 3.1 MB");
        if (page == "splash-install") {
            splash_install(s);
        }
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }
    const int scale = launcher_view_fit(kShotW, kShotH, 0).scale;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    int code = 1;
    if (SDL_CreateWindowAndRenderer("Wings of Freedom Launcher", kSplashW * scale, kSplashH * scale,
                                    SDL_WINDOW_HIDDEN, &window, &renderer)) {
        const char* base = SDL_GetBasePath();
        SDL_Texture* icon = load_icon(renderer, std::string(base != nullptr ? base : "") +
                                                    "assets/icon/icon-32.png");
        SDL_Texture* view = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888,
                                              SDL_TEXTUREACCESS_TARGET, kSplashW, kSplashH);
        SDL_Texture* out =
            SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                              kSplashW * scale, kSplashH * scale);
        if (view != nullptr && out != nullptr) {
            SDL_SetTextureScaleMode(view, SDL_SCALEMODE_NEAREST);
            SDL_SetRenderTarget(renderer, view);
            draw_splash(renderer, s, icon);
            SDL_SetRenderTarget(renderer, out);
            SDL_RenderTexture(renderer, view, nullptr, nullptr);
            code = save_png(renderer, opts.shot) ? 0 : 1;
        }
        for (SDL_Texture* t : {icon, view, out}) {
            if (t != nullptr) {
                SDL_DestroyTexture(t);
            }
        }
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
    } else {
        SDL_Log("window/renderer failed: %s", SDL_GetError());
    }
    SDL_Quit();
    return code;
}

} // namespace

int main(int argc, char** argv) {
    use_parent_console();
    Options opts;
    if (const int parsed = parse_options(argc, argv, opts); parsed != 0) {
        return parsed == 1 ? 0 : 2;
    }
    if (opts.shot != nullptr && std::string_view(opts.page).starts_with("splash")) {
        return shoot_splash(opts);
    }
    SDL_SetAppMetadata("Wings of Freedom Launcher", WOF_LAUNCHER_VERSION,
                       "io.github.swooshiiroll.wingsoffreedom.launcher");
    // The game runs from its own folder, so a relative --game-dir is made absolute first.
    const std::string game_dir = opts.game_dir != nullptr ? absolute_path(opts.game_dir) : "";
    if (opts.game_dir != nullptr) {
        opts.game_dir = game_dir.c_str();
    }
    const bool samples =
        opts.shot != nullptr && opts.game_dir == nullptr && opts.releases == nullptr;
    std::optional<Launcher> launcher;
    if (!samples) {
        launcher.emplace(opts);
        Launcher& L = *launcher;
        if (!L.dir.ok() || !SDL_CreateDirectory(L.versions.c_str())) {
            const std::string why =
                "Can't make the game directory" +
                (L.dir.root().empty() ? std::string(".") : std::string(": ") + L.dir.root());
            SDL_Log("%s", why.c_str());
            if (!opts.list && opts.install == nullptr && opts.play == nullptr &&
                opts.shot == nullptr) {
                SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Wings of Freedom Launcher",
                                         why.c_str(), nullptr);
            }
            return 1;
        }
        L.screen.launcher_version = WOF_LAUNCHER_VERSION;
        clean_parts(L.versions);
        remove_tree(update_folder(L)); // an update that has been installed (or was cut short)
        load_state(L);
        if (opts.list || opts.install != nullptr || opts.play != nullptr) {
            return run_headless(L);
        }
        // The Steam Deck starts fullscreen, until F11 says otherwise.
        const char* deck = SDL_getenv("SteamDeck");
        if (!L.state_file && deck != nullptr && std::string_view(deck) == "1") {
            L.state.fullscreen = true;
        }
        // The list as last seen first; GitHub's replaces it when it comes (not in a shot).
        L.install_mode = read_install_mode();
        if (opts.releases != nullptr) {
            L.offline = !read_releases(L, opts.releases);
            if (!L.offline && opts.shot == nullptr) {
                maybe_self_update(L);
            }
        } else {
            read_releases(L, releases_path(L));
            if (opts.shot == nullptr) {
                start_check(L);
            }
        }
        rebuild(L, {});
    }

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
    SDL_Texture* icon = load_icon(renderer, icons + "icon-16.png");
    if (launcher && launcher->state.fullscreen && opts.shot == nullptr) {
        SDL_SetWindowFullscreen(window, true);
    }

    LauncherScreen sample;
    LauncherScreen& screen = launcher ? launcher->screen : sample;
    int exit_code = 0;
    ViewFit fit{};
    SDL_Texture* view = nullptr;
    // The text size: steps from the window's own (launcher.txt's text_size). `by` 0 resets it.
    int text_step = launcher ? launcher->state.text_size : 0;
    const auto change_text = [&](int by) {
        int w = 0;
        int h = 0;
        SDL_GetRenderOutputSize(renderer, &w, &h);
        text_step = by == 0 ? 0 : launcher_text_step(w, h, text_step, by);
        if (launcher && launcher->state.text_size != text_step) {
            launcher->state.text_size = text_step;
            save_state(*launcher);
        }
    };
    bool running = true;
    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            LauncherAction a;
            const bool ctrl = (SDL_GetModState() & SDL_KMOD_CTRL) != 0;
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            } else if (e.type == SDL_EVENT_KEY_DOWN && ctrl &&
                       (e.key.scancode == SDL_SCANCODE_EQUALS ||
                        e.key.scancode == SDL_SCANCODE_KP_PLUS)) {
                change_text(1);
            } else if (e.type == SDL_EVENT_KEY_DOWN && ctrl &&
                       (e.key.scancode == SDL_SCANCODE_MINUS ||
                        e.key.scancode == SDL_SCANCODE_KP_MINUS)) {
                change_text(-1);
            } else if (e.type == SDL_EVENT_KEY_DOWN && ctrl &&
                       (e.key.scancode == SDL_SCANCODE_0 || e.key.scancode == SDL_SCANCODE_KP_0)) {
                change_text(0);
            } else if (e.type == SDL_EVENT_MOUSE_WHEEL && ctrl) {
                const int flip = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
                const int notches = flip * e.wheel.integer_y;
                if (notches != 0) {
                    change_text(notches > 0 ? 1 : -1);
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat &&
                       e.key.scancode == SDL_SCANCODE_F11) {
                const bool full = (SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN) != 0;
                SDL_SetWindowFullscreen(window, !full);
                if (launcher) {
                    launcher->state.fullscreen = !full;
                    save_state(*launcher);
                }
            } else if (e.type == SDL_EVENT_KEY_DOWN) {
                if (const std::optional<LauncherKey> k = key_of(e.key)) {
                    a = launcher_key(screen, *k);
                }
            } else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                const SDL_FPoint p = mouse_view(renderer, e, fit);
                launcher_point(screen, p.x, p.y);
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN &&
                       e.button.button == SDL_BUTTON_LEFT) {
                const SDL_FPoint p = mouse_view(renderer, e, fit);
                a = launcher_click(screen, p.x, p.y, e.button.clicks >= 2);
            } else if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                const SDL_FPoint p = mouse_view(renderer, e, fit);
                const int flip = e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED ? -1 : 1;
                launcher_wheel(screen, p.x, p.y, flip * e.wheel.integer_y);
            }
            if (launcher) {
                act(*launcher, window, a);
            }
        }
        if (launcher) {
            if (poll_check(*launcher)) {
                rebuild(*launcher, lit_tag(screen));
                if (!launcher->offline) {
                    maybe_self_update(*launcher);
                }
            }
            poll_install(*launcher);
            poll_self_check(*launcher);
            if (poll_self_update(*launcher)) {
                running = false;
            }
        }

        // The view: the window's pixels over the text size's whole scale (a shot: as 1080p).
        int out_w = kShotW;
        int out_h = kShotH;
        if (opts.shot == nullptr) {
            SDL_GetRenderOutputSize(renderer, &out_w, &out_h);
        }
        const ViewFit want = launcher_view_fit(out_w, out_h, text_step);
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
            launcher_fit(screen, want.w, want.h);
            if (samples && sample.rows.empty()) {
                sample_screen(sample, opts.page);
            }
        }
        fit = want;
        SDL_SetRenderTarget(renderer, view);
        launcher::draw_launcher(renderer, screen, icon, fit.w, fit.h);

        // Shown at the whole scale, the last part pixel cropped.
        SDL_Texture* out = nullptr;
        if (opts.shot != nullptr) {
            out = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                    fit.w * fit.scale, fit.h * fit.scale);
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
    if (launcher && launcher->installing) {
        launcher->install.cancel(); // closing mid-install leaves nothing behind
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
