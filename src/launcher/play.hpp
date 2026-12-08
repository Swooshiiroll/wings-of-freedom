#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "launcher/proc.hpp"

namespace wof::launcher {

// The game, run from its own folder (so it finds its assets and tuning.txt), its console output
// going to logs/latest.txt (design/launcher.md, Play).
class GameRun {
  public:
    GameRun() = default;
    ~GameRun();
    GameRun(const GameRun&) = delete;
    GameRun& operator=(const GameRun&) = delete;

    // `folder` and `logs` end in a separator. False, with the reason, if it can't start.
    bool start(const std::string& folder, const std::string& program,
               const std::vector<std::string>& args, const std::string& logs, std::string& error);
    [[nodiscard]] bool running() const noexcept { return proc_.running(); }
    // True once the game has closed, with its exit code.
    bool finished(int& code);

  private:
    void close_log();

    Proc proc_;
    SDL_IOStream* log_ = nullptr;
};

} // namespace wof::launcher
