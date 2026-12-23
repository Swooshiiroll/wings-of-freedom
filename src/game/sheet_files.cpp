#include "game/sheet_files.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace wof::game {

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

std::string signed_db(double db) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%+.1f dB", db);
    return buf;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](char c) {
        return c >= 'a' && c <= 'z' ? static_cast<char>(c - 'a' + 'A') : c;
    });
    return s;
}

std::string pad_to(std::string s, std::size_t width) {
    if (s.size() < width) {
        s.append(width - s.size(), ' ');
    }
    return s;
}

std::optional<std::string> read_text(const std::string& path) {
    std::size_t size = 0;
    void* data = SDL_LoadFile(path.c_str(), &size);
    if (data == nullptr) {
        return std::nullopt;
    }
    std::string text(static_cast<const char*>(data), size);
    SDL_free(data);
    return text;
}

bool save_picture(const Canvas& picture, const std::string& path) {
    std::vector<Colour> pixels = picture.pixels();
    SDL_Surface* s =
        SDL_CreateSurfaceFrom(picture.width(), picture.height(), SDL_PIXELFORMAT_ARGB8888,
                              pixels.data(), picture.width() * 4);
    const bool ok = s != nullptr && SDL_SavePNG(s, path.c_str());
    if (!ok) {
        SDL_Log("saving %s failed: %s", path.c_str(), SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok;
}

bool save_sound(const std::string& folder, const std::string& name, const std::string& title,
                const std::vector<std::int16_t>& samples, const SoundNumbers& n) {
    bool ok = true;
    const std::vector<std::uint8_t> wav = wav_bytes(samples);
    const std::string wav_path = folder + name + ".wav";
    if (!SDL_SaveFile(wav_path.c_str(), wav.data(), wav.size())) {
        SDL_Log("saving %s failed: %s", wav_path.c_str(), SDL_GetError());
        ok = false;
    }
    return save_picture(sound_picture(title, samples, n), folder + name + ".png") && ok;
}

double rms_db(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to) {
    to = std::min(to, s.size());
    if (to <= from) {
        return kSilentDb;
    }
    double sum = 0.0;
    for (std::size_t i = from; i < to; ++i) {
        sum += static_cast<double>(s[i]) * s[i];
    }
    const double rms = std::sqrt(sum / static_cast<double>(to - from));
    return rms > 0.0 ? 20.0 * std::log10(rms / 32768.0) : kSilentDb;
}

} // namespace wof::game
