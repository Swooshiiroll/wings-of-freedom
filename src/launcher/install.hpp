#pragma once

#include <cstdint>
#include <string>

#include "core/releases.hpp"
#include "launcher/proc.hpp"

namespace wof::launcher {

// The releases on GitHub (the repository is public: no account), read once a start.
inline constexpr const char* kReleasesUrl =
    "https://api.github.com/repos/Swooshiiroll/wings-of-freedom/releases?per_page=100";
inline constexpr const char* kUserAgent = "wings-of-freedom-launcher";

// A download with the curl program (design/launcher.md, How it's built) into a file.
class Download {
  public:
    bool start(const std::string& url, const std::string& file, std::string& error);
    // 0 still going, 1 done, -1 failed (error()).
    int poll();
    void cancel();
    [[nodiscard]] std::int64_t bytes() const;
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

  private:
    Proc proc_;
    std::string file_;
    std::string error_;
};

// Installing a version (design/launcher.md, Installing and deleting versions): its download
// for this computer goes to versions/<tag>.download.part, is unpacked into versions/<tag>.part/
// (its top folder dropped), and that is renamed versions/<tag>/ only once it's complete. A
// failed or cancelled install leaves nothing behind.
class Install {
  public:
    enum class Step : std::uint8_t { Downloading, Unpacking, Done, Failed };

    // `versions` ends in a separator.
    bool start(const std::string& versions, const std::string& tag, const ReleaseAsset& asset,
               Platform p, std::string& error);
    // Moves it on: call it every frame.
    void poll();
    void cancel();

    [[nodiscard]] Step step() const noexcept { return step_; }
    [[nodiscard]] const std::string& tag() const noexcept { return tag_; }
    [[nodiscard]] float progress() const;
    [[nodiscard]] std::string detail() const; // "1.2 OF 1.8 MB", "UNPACKING"
    [[nodiscard]] const std::string& error() const noexcept { return error_; }

  private:
    void fail(std::string why);
    void clean();

    Step step_ = Step::Failed;
    std::string versions_;
    std::string tag_;
    std::string archive_; // the download
    std::string part_;    // the folder it's unpacked into
    bool gzip_ = false;
    std::int64_t size_ = 0;
    Platform platform_ = Platform::Windows;
    Download download_;
    Proc unpack_;
    std::string error_;
};

} // namespace wof::launcher
