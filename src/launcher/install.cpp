#include "launcher/install.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <string_view>

#include "launcher/files.hpp"

namespace wof::launcher {
namespace {

// The last line a program printed, for a message: curl and tar say why there.
std::string last_line(const std::string& output) {
    std::string s = output;
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) {
        s.pop_back();
    }
    const auto nl = s.find_last_of('\n');
    s = nl == std::string::npos ? s : s.substr(nl + 1);
    if (s.size() > 120) {
        s = s.substr(0, 117) + "...";
    }
    return s;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; });
    return s;
}

std::string megabytes(std::int64_t bytes) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.1f", static_cast<double>(bytes) / (1024.0 * 1024.0));
    return buf;
}

} // namespace

bool Download::start(const std::string& url, const std::string& file, std::string& error) {
    file_ = file;
    error_.clear();
    SDL_RemovePath(file.c_str());
    // -f: an HTTP error fails; -sS: quiet but for errors; -L: GitHub's downloads redirect.
    if (!proc_.start({"curl", "-fsSL", "--retry", "2", "-A", kUserAgent, "-o", file, url}, error)) {
        error = "CAN'T RUN CURL, WHICH THE LAUNCHER DOWNLOADS WITH (" + error + ").";
        return false;
    }
    return true;
}

int Download::poll() {
    int code = 0;
    if (!proc_.finished(code)) {
        return 0;
    }
    if (code != 0) {
        error_ = last_line(proc_.output());
        if (error_.empty()) {
            error_ = "CURL ENDED WITH CODE " + std::to_string(code);
        }
        SDL_RemovePath(file_.c_str());
        return -1;
    }
    return 1;
}

void Download::cancel() {
    proc_.kill();
    SDL_RemovePath(file_.c_str());
}

std::int64_t Download::bytes() const {
    return std::max<std::int64_t>(0, file_size(file_));
}

bool Install::start(const std::string& versions, const std::string& tag, const ReleaseAsset& asset,
                    const std::string& program, std::string& error) {
    versions_ = versions;
    tag_ = tag;
    archive_ = versions + tag + ".download.part";
    part_ = versions + tag + ".part";
    gzip_ = asset.name.ends_with(".tar.gz");
    size_ = asset.size;
    program_ = program;
    error_.clear();
    clean();
    if (!download_.start(asset.url, archive_, error)) {
        step_ = Step::Failed;
        return false;
    }
    step_ = Step::Downloading;
    return true;
}

void Install::poll() {
    if (step_ == Step::Downloading) {
        const int done = download_.poll();
        if (done < 0) {
            fail("THE DOWNLOAD FAILED: " + upper(download_.error()));
        } else if (done > 0) {
            std::string why;
            // tar unpacks zips too (Windows' own tar is bsdtar); the top folder is dropped.
            if (!SDL_CreateDirectory(part_.c_str()) ||
                !unpack_.start(
                    {"tar", gzip_ ? "-xzf" : "-xf", archive_, "--strip-components=1", "-C", part_},
                    why)) {
                fail("CAN'T RUN TAR, WHICH THE LAUNCHER UNPACKS WITH (" + upper(why) + ").");
                return;
            }
            step_ = Step::Unpacking;
        }
        return;
    }
    if (step_ != Step::Unpacking) {
        return;
    }
    int code = 0;
    if (!unpack_.finished(code)) {
        return;
    }
    if (code != 0) {
        fail("UNPACKING FAILED: " + upper(last_line(unpack_.output())));
        return;
    }
    SDL_RemovePath(archive_.c_str());
    if (file_size(part_ + "/" + program_) < 0) {
        fail("THE DOWNLOAD DIDN'T HOLD " + upper(program_) + ".");
        return;
    }
    const std::string folder = versions_ + tag_;
    if (!SDL_RenamePath(part_.c_str(), folder.c_str())) {
        fail("CAN'T MOVE THE NEW VERSION INTO PLACE: " + upper(SDL_GetError()));
        return;
    }
    step_ = Step::Done;
}

void Install::cancel() {
    download_.cancel();
    unpack_.kill();
    clean();
    step_ = Step::Failed;
    error_ = "CANCELLED";
}

float Install::progress() const {
    if (step_ == Step::Downloading) {
        return size_ > 0 ? std::min(0.95f, 0.95f * static_cast<float>(download_.bytes()) /
                                               static_cast<float>(size_))
                         : 0.0f;
    }
    return step_ == Step::Unpacking ? 0.97f : step_ == Step::Done ? 1.0f : 0.0f;
}

std::string Install::detail() const {
    if (step_ == Step::Downloading) {
        return "DOWNLOADING " + megabytes(download_.bytes()) + " OF " + megabytes(size_) + " MB";
    }
    return step_ == Step::Unpacking ? "UNPACKING" : std::string{};
}

void Install::fail(std::string why) {
    SDL_Log("installing %s failed: %s", tag_.c_str(), why.c_str());
    error_ = std::move(why);
    step_ = Step::Failed;
    clean();
}

void Install::clean() {
    SDL_RemovePath(archive_.c_str());
    remove_tree(part_);
}

bool LauncherUpdate::start(const std::string& folder, const ReleaseAsset& asset, Platform p,
                           std::string& error) {
    error_.clear();
    remove_tree(folder); // an earlier update's leftovers
    if (!SDL_CreateDirectory(folder.c_str())) {
        error = "CAN'T MAKE " + folder + ": " + upper(SDL_GetError());
        step_ = Step::Failed;
        return false;
    }
    size_ = asset.size;
    archive_ = p == Platform::Linux;
    if (archive_) {
        unpacked_ = folder + "new/";
        if (!install_.start(folder, "new", asset, launcher_program(p), error)) {
            step_ = Step::Failed;
            return false;
        }
    } else {
        file_ = folder + asset.name;
        if (!download_.start(asset.url, file_, error)) {
            step_ = Step::Failed;
            return false;
        }
    }
    step_ = Step::Downloading;
    return true;
}

void LauncherUpdate::poll() {
    if (step_ != Step::Downloading && step_ != Step::Unpacking) {
        return;
    }
    if (archive_) {
        install_.poll();
        switch (install_.step()) {
        case Install::Step::Downloading:
            return;
        case Install::Step::Unpacking:
            step_ = Step::Unpacking;
            return;
        case Install::Step::Done:
            step_ = Step::Ready;
            return;
        case Install::Step::Failed:
            error_ = install_.error();
            step_ = Step::Failed;
            return;
        }
        return;
    }
    const int done = download_.poll();
    if (done < 0) {
        error_ = "THE DOWNLOAD FAILED: " + upper(download_.error());
        step_ = Step::Failed;
    } else if (done > 0 && size_ > 0 && file_size(file_) != size_) {
        error_ = "THE DOWNLOAD WAS CUT SHORT.";
        SDL_RemovePath(file_.c_str());
        step_ = Step::Failed;
    } else if (done > 0) {
        step_ = Step::Ready;
    }
}

void LauncherUpdate::cancel() {
    if (archive_) {
        install_.cancel();
    } else {
        download_.cancel();
    }
    step_ = Step::Failed;
    error_ = "CANCELLED";
}

float LauncherUpdate::progress() const {
    if (archive_) {
        return install_.progress();
    }
    if (step_ == Step::Ready) {
        return 1.0f;
    }
    return size_ > 0
               ? std::min(1.0f, static_cast<float>(download_.bytes()) / static_cast<float>(size_))
               : 0.0f;
}

std::string LauncherUpdate::detail() const {
    if (archive_) {
        // The splash already says what's downloading: "1.2 OF 3.1 MB", not "DOWNLOADING ...".
        std::string d = install_.detail();
        constexpr std::string_view kWord = "DOWNLOADING ";
        if (d.starts_with(kWord)) {
            d.erase(0, kWord.size());
        }
        return d;
    }
    return step_ == Step::Downloading
               ? megabytes(download_.bytes()) + " OF " + megabytes(size_) + " MB"
               : std::string{};
}

} // namespace wof::launcher
