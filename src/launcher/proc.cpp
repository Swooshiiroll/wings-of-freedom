#include "launcher/proc.hpp"

namespace wof::launcher {
namespace {

constexpr std::size_t kKeepOutput = 8192; // the end of a program's output is what says why

} // namespace

Proc::~Proc() {
    kill();
}

bool Proc::start(const std::vector<std::string>& args, std::string& error,
                 const std::string& folder, SDL_IOStream* output) {
    kill();
    out_.clear();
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
    collect_ = output == nullptr;
    if (collect_) {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER, SDL_PROCESS_STDIO_APP);
    } else {
        SDL_SetNumberProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_NUMBER,
                              SDL_PROCESS_STDIO_REDIRECT);
        SDL_SetPointerProperty(props, SDL_PROP_PROCESS_CREATE_STDOUT_POINTER, output);
    }
    SDL_SetBooleanProperty(props, SDL_PROP_PROCESS_CREATE_STDERR_TO_STDOUT_BOOLEAN, true);
    p_ = SDL_CreateProcessWithProperties(props);
    SDL_DestroyProperties(props);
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
    if (!SDL_WaitProcess(p_, false, &code)) {
        return false;
    }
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

} // namespace wof::launcher
