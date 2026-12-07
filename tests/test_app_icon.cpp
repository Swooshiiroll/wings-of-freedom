// The app icon (#249): the pictures tools/icon/make.ps1 draws, and the names that tie the Linux
// launcher to the game.
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;
using Bytes = std::vector<std::uint8_t>;

constexpr std::array<std::uint32_t, 6> kSizes{16, 32, 48, 64, 128, 256};
constexpr std::array<std::uint8_t, 8> kPngStart{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};

[[nodiscard]] fs::path project_dir() {
    return fs::path(WOF_ASSETS_DIR).parent_path();
}

[[nodiscard]] Bytes bytes_of(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

[[nodiscard]] std::string text_of(const fs::path& path) {
    const Bytes bytes = bytes_of(path);
    return std::string(bytes.begin(), bytes.end());
}

[[nodiscard]] Bytes icon_picture(std::uint32_t size) {
    return bytes_of(fs::path(WOF_ASSETS_DIR) / "icon" / ("icon-" + std::to_string(size) + ".png"));
}

// `count` bytes from `at` as one number; PNG writes the high byte first, .ico the low one.
[[nodiscard]] std::uint32_t big_endian(const Bytes& b, std::size_t at, std::size_t count) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        value = (value << 8U) | b[at + i];
    }
    return value;
}

[[nodiscard]] std::uint32_t little_endian(const Bytes& b, std::size_t at, std::size_t count) {
    std::uint32_t value = 0;
    for (std::size_t i = count; i > 0; --i) {
        value = (value << 8U) | b[at + i - 1];
    }
    return value;
}

} // namespace

TEST_CASE("the app icon has every size as a square PNG") {
    for (const std::uint32_t size : kSizes) {
        CAPTURE(size);
        const Bytes png = icon_picture(size);
        REQUIRE(png.size() > 24);
        CHECK(std::equal(kPngStart.begin(), kPngStart.end(), png.begin()));
        // The first chunk (IHDR) starts with the width and the height.
        CHECK(big_endian(png, 16, 4) == size);
        CHECK(big_endian(png, 20, 4) == size);
    }
}

TEST_CASE("the .ico for the Windows exe holds those same pictures") {
    const Bytes ico = bytes_of(fs::path(WOF_ASSETS_DIR) / "icon" / "wings-of-freedom.ico");
    REQUIRE(ico.size() > 6 + 16 * kSizes.size());
    CHECK(little_endian(ico, 0, 2) == 0);
    CHECK(little_endian(ico, 2, 2) == 1); // an icon, not a cursor
    REQUIRE(little_endian(ico, 4, 2) == kSizes.size());
    for (std::size_t i = 0; i < kSizes.size(); ++i) {
        CAPTURE(kSizes[i]);
        const std::size_t entry = 6 + 16 * i;
        const std::uint32_t edge = kSizes[i] % 256; // 0 stands for 256
        CHECK(ico[entry] == edge);
        CHECK(ico[entry + 1] == edge);
        const std::size_t length = little_endian(ico, entry + 8, 4);
        const std::size_t at = little_endian(ico, entry + 12, 4);
        REQUIRE(at + length <= ico.size());
        const Bytes png = icon_picture(kSizes[i]);
        REQUIRE(png.size() == length);
        CHECK(std::equal(png.begin(), png.end(), ico.begin() + static_cast<std::ptrdiff_t>(at)));
    }
}

TEST_CASE("the Linux menu entries are named for the app IDs the game and launcher give SDL") {
    const std::string id = "io.github.swooshiiroll.wingsoffreedom";
    const std::string game = text_of(project_dir() / "src" / "game" / "main.cpp");
    const std::string game_entry = text_of(project_dir() / "tools" / "install-desktop.sh");
    const std::string launcher = text_of(project_dir() / "src" / "launcher" / "main.cpp");
    const std::string launcher_entry =
        text_of(project_dir() / "tools" / "installer" / "install.sh");
    CHECK(game.find('"' + id + '"') != std::string::npos);
    CHECK(game_entry.find("APP_ID=" + id + "\n") != std::string::npos);
    CHECK(launcher.find('"' + id + ".launcher\"") != std::string::npos);
    CHECK(launcher_entry.find("APP_ID=" + id + ".launcher\n") != std::string::npos);
    for (const std::uint32_t size : kSizes) {
        CAPTURE(size);
        CHECK(game_entry.find(std::to_string(size)) != std::string::npos);
        CHECK(launcher_entry.find(std::to_string(size)) != std::string::npos);
    }
}
