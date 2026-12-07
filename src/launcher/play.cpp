#include "launcher/play.hpp"

#include "launcher/files.hpp"

namespace wof::launcher {

GameRun::~GameRun() {
    close_log();
}

bool GameRun::start(const std::string& folder, const std::string& program,
                    const std::vector<std::string>& args, const std::string& logs,
                    std::string& error) {
    SDL_CreateDirectory(logs.c_str());
    rotate_logs(logs);
    close_log();
    log_ = SDL_IOFromFile((logs + "latest.txt").c_str(), "wb");
    if (log_ == nullptr) {
        SDL_Log("no game log (%s): its output is dropped", SDL_GetError());
    }
    std::vector<std::string> argv{folder + program};
    argv.insert(argv.end(), args.begin(), args.end());
    if (log_ != nullptr ? !proc_.start(argv, error, folder, log_)
                        : !proc_.start(argv, error, folder)) {
        close_log();
        return false;
    }
    return true;
}

bool GameRun::finished(int& code) {
    if (!proc_.finished(code)) {
        return false;
    }
    close_log();
    return true;
}

void GameRun::close_log() {
    if (log_ != nullptr) {
        SDL_CloseIO(log_);
        log_ = nullptr;
    }
}

} // namespace wof::launcher
