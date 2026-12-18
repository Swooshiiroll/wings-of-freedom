#pragma once

#include <cstdint>
#include <string>

#include "core/releases.hpp"
#include "launcher/proc.hpp"

namespace wof::launcher {

// The releases on GitHub (the repository is public: no account), read once a start, a page of
// kReleasesPerPage at a time (#386): releases_url(1), then 2... while each page is full.
inline constexpr const char* kReleasesUrl =
    "https://api.github.com/repos/Swooshiiroll/wings-of-freedom/releases";
[[nodiscard]] inline std::string releases_url(int page) {
    return std::string(kReleasesUrl) + "?per_page=" + std::to_string(kReleasesPerPage) +
           "&page=" + std::to_string(page);
}
// GitHub's Latest release: always the launcher's own (launcher-vX.Y.Z), as game releases are
// published "not latest" (design/launcher.md, The launcher's own releases).
inline constexpr const char* kLatestUrl =
    "https://api.github.com/repos/Swooshiiroll/wings-of-freedom/releases/latest";
// A version's page, with its release notes: this and the tag.
inline constexpr const char* kReleasePage =
    "https://github.com/Swooshiiroll/wings-of-freedom/releases/tag/";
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

    // `versions` ends in a separator. `program`: the file the unpacked download must hold (the
    // game's program, or the launcher's for its own update).
    bool start(const std::string& versions, const std::string& tag, const ReleaseAsset& asset,
               const std::string& program, std::string& error);
    // Moves it on: call it every frame.
    void poll();
    void cancel();

    [[nodiscard]] Step step() const noexcept { return step_; }
    [[nodiscard]] const std::string& tag() const noexcept { return tag_; }
    [[nodiscard]] float progress() const;
    [[nodiscard]] std::string detail() const; // "DOWNLOADING 1.2 OF 1.8 MB", "UNPACKING"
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
    std::string program_;
    Download download_;
    Proc unpack_;
    std::string error_;
};

// The launcher's own update (design/launcher.md, The update check at start), into
// launcher-update/ in the game directory: the setup on Windows; on Linux the tar.gz, unpacked
// (with an Install) into launcher-update/new/.
class LauncherUpdate {
  public:
    enum class Step : std::uint8_t { Downloading, Unpacking, Ready, Failed };
    // `folder` ends in a separator; it's emptied first.
    bool start(const std::string& folder, const ReleaseAsset& asset, Platform p,
               std::string& error);
    // Moves it on: call it every frame.
    void poll();
    void cancel();
    [[nodiscard]] Step step() const noexcept { return step_; }
    [[nodiscard]] float progress() const;
    [[nodiscard]] std::string detail() const; // "1.2 OF 3.1 MB" (Linux: then "UNPACKING")
    [[nodiscard]] const std::string& error() const noexcept { return error_; }
    // Once Ready: the setup (Windows), and the unpacked folder ending in a separator (Linux).
    [[nodiscard]] const std::string& download() const noexcept { return file_; }
    [[nodiscard]] const std::string& unpacked() const noexcept { return unpacked_; }

  private:
    Step step_ = Step::Failed;
    bool archive_ = false; // Linux: unpacked by install_
    std::string file_;
    std::string unpacked_;
    std::int64_t size_ = 0;
    Download download_;
    Install install_;
    std::string error_;
};

} // namespace wof::launcher
