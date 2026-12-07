#include "launcher/proc.hpp"

#include <cstdio>

#ifdef SDL_PLATFORM_WINDOWS
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace wof::launcher {
namespace {

constexpr std::size_t kKeepOutput = 8192; // the end of a program's output is what says why

// On Windows every program runs in SDL's "background" mode: the only way SDL starts a console
// program (curl, tar, the game) without a console window of its own, now that the launcher is a
// windowed program with none to share. SDL then reports every exit code as 0, so the real one is
// read from the process handle (exit_code below).
#ifdef SDL_PLATFORM_WINDOWS
constexpr bool kNoWindow = true;
#else
constexpr bool kNoWindow = false;
#endif

SDL_Process* create(const std::vector<std::string>& args, const std::string& folder,
                    SDL_IOStream* output, bool collect, bool background) {
    std::vector<const char*> argv;
    argv.reserve(args.size() + 1);
    for (const std::string& a : args) {
        argv.push_back(a.c_str());
    }
    argv.push_back(nullptr);
    const SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, argv.data());
    if (!folder.empty()) {
        SDL_SetStringProperty(props, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING,
                              folder.c_str());
    }
    if (collect) {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    } else if (output != nullptr) {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER,
                              SDL_PROCESS_STDIO_REDIRECT);
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_POINTER, output);
    } else {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_NULL);
    }
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, background);
    SDL_Process* p = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
    return p;
}

// The exit code of an ended process: SDL's, or on Windows the process's own (see kNoWindow). SDL
// keeps its handle open until SDL_DestroyProcess, so the ended process is still there to ask.
int exit_code(SDL_Process* p, int sdl_code) {
#ifdef SDL_PLATFORM_WINDOWS
    const auto pid = static_cast<DWORD>(
        SDL_GetNumberProperty(SDL_GetProcessProperties(p), SDL_PROP_PROCESS_PID_NUMBER, 0));
    const HANDLE handle = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (handle != nullptr) {
        DWORD rc = 0;
        const bool got = GetExitCodeProcess(handle, &rc) != 0;
        CloseHandle(handle);
        if (got) {
            return static_cast<int>(rc);
        }
    }
#else
    (void)p;
#endif
    return sdl_code;
}

} // namespace

Proc::~Proc() {
    kill();
}

bool Proc::start(const std::vector<std::string>& args, std::string& error,
                 const std::string& folder, SDL_IOStream* output) {
    kill();
    out_.clear();
    collect_ = output == nullptr;
    p_ = create(args, folder, output, collect_, kNoWindow);
    if (p_ == nullptr) {
        error = SDL_GetError();
        return false;
    }
    return true;
}

void Proc::drain() {
    if (p_ == nullptr || !collect_) {
        return;
    }
    SDL_IOStream* from = SDL_GetProcessOutput(p_);
    if (from == nullptr) {
        return;
    }
    char buf[1024];
    for (;;) {
        const std::size_t n = SDL_ReadIO(from, buf, sizeof buf); // never waits for more
        if (n == 0) {
            break;
        }
        out_.append(buf, n);
    }
    if (out_.size() > kKeepOutput) {
        out_.erase(0, out_.size() - kKeepOutput);
    }
}

bool Proc::finished(int& code) {
    if (p_ == nullptr) {
        code = -1;
        return true;
    }
    drain();
    int sdl_code = 0;
    if (!SDL_WaitProcess(p_, false, &sdl_code)) {
        return false;
    }
    code = exit_code(p_, sdl_code);
    drain();
    SDL_DestroyProcess(p_);
    p_ = nullptr;
    return true;
}

void Proc::kill() {
    if (p_ == nullptr) {
        return;
    }
    SDL_KillProcess(p_, true);
    SDL_WaitProcess(p_, true, nullptr);
    SDL_DestroyProcess(p_);
    p_ = nullptr;
}

bool start_detached(const std::vector<std::string>& args, std::string& error,
                    const std::string& folder) {
    SDL_Process* p = create(args, folder, nullptr, false, true);
    if (p == nullptr) {
        error = SDL_GetError();
        return false;
    }
    SDL_DestroyProcess(p); // lets go of it; it keeps running
    return true;
}

void use_parent_console() {
#ifdef SDL_PLATFORM_WINDOWS
    // Output already going somewhere (a pipe, a file) is left alone.
    const HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out != nullptr && out != INVALID_HANDLE_VALUE) {
        return;
    }
    if (AttachConsole(ATTACH_PARENT_PROCESS) != 0) {
        FILE* ignored = nullptr;
        freopen_s(&ignored, "CONOUT$", "w", stdout);
        freopen_s(&ignored, "CONOUT$", "w", stderr);
    }
#endif
}

} // namespace wof::launcher
