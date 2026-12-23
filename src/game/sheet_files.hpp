#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "core/canvas.hpp"
#include "core/sound_sheet.hpp"

namespace wof::game {

// What the sound sheet's parts share (game/engine_sheet, gun_sheet and hit_sheet): numbers as text,
// and reading and writing its files. A file that can't be saved is logged.

[[nodiscard]] std::string fixed(double v, int places);
// Decibels with their sign: "+5.8 dB".
[[nodiscard]] std::string signed_db(double db);
[[nodiscard]] std::string upper(std::string s);
[[nodiscard]] std::string pad_to(std::string s, std::size_t width);

[[nodiscard]] std::optional<std::string> read_text(const std::string& path);
[[nodiscard]] bool save_picture(const Canvas& picture, const std::string& path);
// The WAV and the picture of `samples` as NAME.wav and NAME.png; false if either didn't save.
[[nodiscard]] bool save_sound(const std::string& folder, const std::string& name,
                              const std::string& title, const std::vector<std::int16_t>& samples,
                              const SoundNumbers& n);

// The RMS (dBFS) of samples [from, to).
[[nodiscard]] double rms_db(const std::vector<std::int16_t>& s, std::size_t from, std::size_t to);

} // namespace wof::game
