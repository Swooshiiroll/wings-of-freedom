#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace wof::launcher {

// A program the launcher runs (curl, tar, the game) through SDL's process functions
// (design/launcher.md, How it's built), polled each frame so the window stays live.
class Proc {
  public:
    Proc() = default;
    ~Proc();
    Proc(const Proc&) = delete;
    Proc& operator=(const Proc&) = delete;

    // Starts `args` (args[0] the program, looked up on the PATH unless it's a path). Its output
    // (and errors) goes to `output` if given, else it's collected (output()). `folder`: its
    // working folder (empty: the launcher's). False, with the reason, if it can't start.
    bool start(const std::vector<std::string>& args, std::string& error,
               const std::string& folder = {}, SDL_IOStream* output = nullptr);
    [[nodiscard]] bool running() const noexcept { return p_ != nullptr; }
    // True once it has ended, with its exit code.
    bool finished(int& code);
    // Stops it, and waits for it to go.
    void kill();
    // What it printed (the last few kilobytes), when collected.
    [[nodiscard]] const std::string& output() const noexcept { return out_; }

  private:
    void drain();

    SDL_Process* p_ = nullptr;
    bool collect_ = false;
    std::string out_;
};

} // namespace wof::launcher
