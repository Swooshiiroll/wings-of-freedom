#include "game/sound_board.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "core/pad_icons.hpp"
#include "core/sound_sheet.hpp"
#include "game/ui_draw.hpp"

namespace wof::game {
namespace {

constexpr float kLine = 10.0f; // a text line's height

constexpr SDL_Color kBox{16, 20, 28, 255};
constexpr SDL_Color kLit{70, 82, 104, 255};
constexpr SDL_Color kMid{52, 62, 80, 255};

std::string fixed(double v, int places) {
    char buf[32];
    std::snprintf(buf, sizeof buf, "%.*f", places, v);
    return buf;
}

// Text cut to `chars` characters.
std::string cut(const std::string& s, std::size_t chars) {
    return s.size() <= chars ? s : s.substr(0, chars > 0 ? chars - 1 : 0) + "~";
}

// The key-hint lines, with the pad's X and Y for F and M while a pad is prompting (main.cpp maps
// X to the fly-by and Y to the muffle on the board); ui::prompt swaps the rest.
std::vector<std::string> hints() {
    const bool pad = ui::prompting().has_value();
    const std::string fly = pad ? std::string(1, pad_token(PadButton::X)) : "F";
    const std::string muffle = pad ? std::string(1, pad_token(PadButton::Y)) : "M";
    return {ui::prompt("UP/DOWN PICK   ENTER PLAY   " + fly + " FLY-BY   " + muffle + " MUFFLE"),
            ui::prompt("Left/Right THROTTLE   ESC BACK")};
}

} // namespace

void SoundBoard::open(Audio* audio) {
    if (audio != nullptr) {
        audio->ignore_mute(true);
    }
    sent_master_ = -1;
    sent_effects_ = -1;
    sent_music_ = -1;
    sent_background_ = -1;
}

void SoundBoard::close(Audio* audio) {
    stop(audio);
    if (audio != nullptr) {
        audio->ignore_mute(false);
    }
}

int SoundBoard::rows(const SoundLibrary& library) const noexcept {
    return static_cast<int>(library.sounds().size() + library.music().size());
}

const SoundEntry* SoundBoard::picked(const SoundLibrary& library) const noexcept {
    const auto at = static_cast<std::size_t>(row_);
    return row_ >= 0 && at < library.sounds().size() ? &library.sounds()[at] : nullptr;
}

VoiceParams SoundBoard::heard(const SoundParams& p) const noexcept {
    VoiceParams v;
    v.pitch = loop_ ? throttle_pitch(static_cast<float>(throttle_) / 100.0f) : 1.0f;
    v.muffle_hz = muffle_ ? muffle_hz(1.0f, 0.0f, p) : kOpenHz;
    if (fly_) {
        const Heard h = fly_by_heard(fly_s_, p);
        v.gain = h.gain;
        v.pan = h.pan;
        v.pitch *= h.pitch;
    }
    return v;
}

void SoundBoard::stop(Audio* audio) {
    if (audio != nullptr) {
        audio->stop(voice_);
    }
    voice_ = Voice{};
    playing_ = false;
    fly_ = false;
}

void SoundBoard::start(Audio* audio, const SoundLibrary& library, const SoundParams& p, bool fly) {
    stop(audio);
    const SoundEntry* e = picked(library);
    if (e == nullptr || !e->ok() || audio == nullptr) {
        return;
    }
    loop_ = e->parse.recipe.loop;
    fly_ = fly;
    fly_s_ = 0.0f;
    played_s_ = 0.0f;
    length_s_ = static_cast<float>(e->samples.size()) / static_cast<float>(kSampleRate);
    PlayOptions how;
    how.pauses = false; // the board plays on over a paused game
    voice_ = audio->start(audio->sound(e->name), heard(p), how);
    playing_ = voice_.valid();
    fly_ = fly_ && playing_;
}

bool SoundBoard::key(std::optional<MenuInput> nav, SDL_Scancode key, Audio* audio,
                     const SoundLibrary& library, const SoundParams& p) {
    const int n = rows(library);
    const auto pick = [&](int dir) {
        const int to = std::clamp(row_ + dir, 0, std::max(0, n - 1));
        if (to != row_) {
            stop(audio);
            row_ = to;
            const auto at = static_cast<std::size_t>(row_);
            row_name_ = at < library.sounds().size()
                            ? library.sounds()[at].name
                            : library.music()[at - library.sounds().size()];
        }
    };
    const auto set_throttle = [&](int by) {
        throttle_ = std::clamp(throttle_ + by, 0, 100);
        if (playing_ && loop_ && audio != nullptr) {
            audio->set(voice_, heard(p));
        }
    };
    if (nav) {
        switch (*nav) {
        case MenuInput::Up:
            pick(-1);
            break;
        case MenuInput::Down:
            pick(1);
            break;
        case MenuInput::Left:
            set_throttle(-10);
            break;
        case MenuInput::Right:
            set_throttle(10);
            break;
        case MenuInput::Select:
            if (playing_ && loop_ && !fly_) {
                stop(audio); // a loop: Enter again stops it
            } else {
                start(audio, library, p, false);
            }
            break;
        case MenuInput::Back:
            return true;
        default:
            break;
        }
        return false;
    }
    if (key == SDL_SCANCODE_F) {
        start(audio, library, p, true);
    } else if (key == SDL_SCANCODE_M) {
        muffle_ = !muffle_;
        if (playing_ && audio != nullptr) {
            audio->set(voice_, heard(p));
        }
    }
    return false;
}

void SoundBoard::update(float dt, Audio* audio, const SoundLibrary& library, const SoundParams& p,
                        const Settings& s, bool focused) {
    // It follows the volumes and Quiet in Background (and plays whatever the mute says: open).
    if (audio != nullptr) {
        if (s.master_volume != sent_master_ || s.effects_volume != sent_effects_ ||
            s.music_volume != sent_music_) {
            audio->set_volumes(s.master_volume, s.effects_volume, s.music_volume);
            sent_master_ = s.master_volume;
            sent_effects_ = s.effects_volume;
            sent_music_ = s.music_volume;
        }
        const int background = s.quiet_in_background && !focused ? 1 : 0;
        if (background != sent_background_) {
            audio->set_background(background != 0);
            sent_background_ = background;
        }
    }
    // The lists changed (a recipe read again, one added): the same row by name, and a loop
    // playing starts again with its new recipe.
    if (library.version() != seen_) {
        seen_ = library.version();
        const std::vector<SoundEntry>& sounds = library.sounds();
        const std::vector<std::string>& music = library.music();
        int found = -1;
        for (std::size_t i = 0; i < sounds.size() && found < 0; ++i) {
            found = sounds[i].name == row_name_ ? static_cast<int>(i) : -1;
        }
        for (std::size_t i = 0; i < music.size() && found < 0; ++i) {
            found = music[i] == row_name_ ? static_cast<int>(sounds.size() + i) : -1;
        }
        row_ = found >= 0 ? found : std::clamp(row_, 0, std::max(0, rows(library) - 1));
        const auto at = static_cast<std::size_t>(row_);
        row_name_ = at < sounds.size()                  ? sounds[at].name
                    : at - sounds.size() < music.size() ? music[at - sounds.size()]
                                                        : std::string();
        if (playing_ && loop_ && !fly_) {
            start(audio, library, p, false);
        }
    }
    if (!playing_ || audio == nullptr) {
        return;
    }
    const float pitch = heard(p).pitch;
    played_s_ += dt * (loop_ ? 1.0f : pitch); // a one-shot's place in its samples
    if (fly_) {
        fly_s_ += dt;
        if (fly_s_ >= kFlyBySeconds) {
            stop(audio);
            return;
        }
        if (!loop_ && played_s_ >= length_s_) {
            // A one-shot flies past again and again, back to back.
            audio->stop(voice_);
            PlayOptions how;
            how.pauses = false;
            const SoundEntry* e = picked(library);
            voice_ = e != nullptr ? audio->start(audio->sound(e->name), heard(p), how) : Voice{};
            played_s_ = 0.0f;
            playing_ = voice_.valid();
            fly_ = playing_;
        } else {
            audio->set(voice_, heard(p));
        }
    } else if (!loop_ && played_s_ >= length_s_) {
        stop(audio); // it has ended: its handle back
    }
}

void SoundBoard::draw(SDL_Renderer* r, const SoundLibrary& library, const Settings& s,
                      bool has_audio, const SoundParams& p, int view_w, int view_h) const {
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    ui::fill(r, {0.0f, 0.0f, w, h}, ui::kBackground);
    ui::centred(r, 0.0f, w, 6.0f, "SOUND BOARD", ui::kTitle);
    if (s.mute) {
        ui::text_right(r, w - 8.0f, 6.0f, "MUTED IN GAME", ui::kWarn);
    }

    // The list: the sounds, then the tunes.
    const float list_x = 8.0f;
    const float top = 22.0f;
    const float list_w = 148.0f;
    const float bottom = h - 26.0f;
    ui::fill(r, {list_x, top, list_w, bottom - top}, ui::kPanel);
    struct Line {
        std::string text;
        SDL_Color colour;
        int row; // -1: a heading
    };
    std::vector<Line> lines;
    const std::vector<SoundEntry>& sounds = library.sounds();
    const std::vector<std::string>& music = library.music();
    const std::size_t chars = static_cast<std::size_t>((list_w - 12.0f) / ui::kGlyph);
    lines.push_back({"SOUNDS (" + std::to_string(sounds.size()) + ")", ui::kDim, -1});
    if (sounds.empty()) {
        lines.push_back({"NONE FOUND", ui::kOff, -1});
    }
    for (std::size_t i = 0; i < sounds.size(); ++i) {
        const SoundEntry& e = sounds[i];
        const std::string name = (e.custom ? "*" : "") + e.name;
        lines.push_back({cut(name, chars), e.ok() ? ui::kText : ui::kBad, static_cast<int>(i)});
    }
    lines.push_back({"", ui::kDim, -1});
    lines.push_back({"MUSIC (" + std::to_string(music.size()) + ")", ui::kDim, -1});
    if (music.empty()) {
        // (the list is 17 characters wide)
        lines.push_back({"NONE YET: THE", ui::kOff, -1});
        lines.push_back({"TUNES COME WITH", ui::kOff, -1});
        lines.push_back({"M1 (#213)", ui::kOff, -1});
    }
    for (std::size_t i = 0; i < music.size(); ++i) {
        lines.push_back({cut(music[i], chars), ui::kText, static_cast<int>(sounds.size() + i)});
    }
    const int shown = std::max(1, static_cast<int>((bottom - top - 4.0f) / kLine));
    int lit_line = 0;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        lit_line = lines[i].row == row_ ? static_cast<int>(i) : lit_line;
    }
    const int first =
        std::clamp(lit_line - shown / 2, 0, std::max(0, static_cast<int>(lines.size()) - shown));
    for (int i = first; i < static_cast<int>(lines.size()) && i < first + shown; ++i) {
        const Line& line = lines[static_cast<std::size_t>(i)];
        const float y = top + 2.0f + static_cast<float>(i - first) * kLine;
        const bool lit = line.row >= 0 && line.row == row_;
        if (lit) {
            ui::fill(r, {list_x + 2.0f, y, list_w - 4.0f, kLine - 1.0f}, kLit);
        }
        ui::text(r, list_x + 6.0f, y + 1.0f, line.text,
                 lit && line.colour.r == ui::kText.r ? ui::kTitle : line.colour);
    }

    // The picked one.
    const float px = list_x + list_w + 8.0f;
    const float pw = w - px - 8.0f;
    ui::fill(r, {px, top, pw, bottom - top}, ui::kPanel);
    const std::size_t wide = static_cast<std::size_t>((pw - 12.0f) / ui::kGlyph);
    const SoundEntry* e = picked(library);
    const auto at = static_cast<std::size_t>(row_);
    const bool tune = e == nullptr && at >= sounds.size() && at - sounds.size() < music.size();
    float y = top + 4.0f;
    const auto say = [&](const std::string& text, SDL_Color c) {
        ui::text(r, px + 6.0f, y, cut(text, wide), c);
        y += kLine;
    };
    if (e != nullptr) {
        say(e->name + (e->custom ? " (CUSTOM)" : ""), ui::kTitle);
        const Recipe& rec = e->parse.recipe;
        const double secs = static_cast<double>(rec.length) / kSampleRate;
        // (the panel is 37 characters wide at 1080p's 480 x 270 view)
        say(rec.loop ? "LOOP (SHOWN: ITS " + fixed(secs, 2) + " S PREVIEW)"
                     : "ONE-SHOT: " + fixed(secs, 2) + " S",
            ui::kDim);
    } else if (tune) {
        say(music[at - sounds.size()], ui::kTitle);
        say("TUNE: PLAYS FROM M1 (#213)", ui::kDim);
    } else {
        say("NOTHING TO PICK", ui::kDim);
    }
    // The waveform, or why there's none.
    const float bx = px + 6.0f;
    const float by = y + 4.0f;
    const float bw = pw - 12.0f;
    const float bh = std::max(40.0f, std::floor((bottom - top) * 0.42f));
    ui::fill(r, {bx, by, bw, bh}, kBox);
    if (e != nullptr && e->ok()) {
        ui::fill(r, {bx, by + std::floor(bh * 0.5f), bw, 1.0f}, kMid);
        const std::vector<WaveColumn> cols = wave_columns(e->samples, static_cast<int>(bw));
        const float half = std::floor(bh * 0.5f) - 1.0f;
        for (std::size_t i = 0; i < cols.size(); ++i) {
            const float hi = std::round(static_cast<float>(cols[i].high) / 32768.0f * half);
            const float lo = std::round(static_cast<float>(cols[i].low) / 32768.0f * half);
            const float mid = by + std::floor(bh * 0.5f);
            ui::fill(r,
                     {bx + static_cast<float>(i), mid - hi, 1.0f, std::max(1.0f, hi - lo + 1.0f)},
                     ui::kGood);
        }
        if (playing_ && !loop_ && !fly_ && length_s_ > 0.0f) {
            const float x = bx + std::floor(std::min(1.0f, played_s_ / length_s_) * (bw - 1.0f));
            ui::fill(r, {x, by, 1.0f, bh}, ui::kTitle);
        }
    } else if (e != nullptr && !e->read) {
        float ey = by + 4.0f;
        for (const std::string& part : ui::wrap("CAN'T READ " + e->path, wide - 1)) {
            ui::text(r, bx + 4.0f, ey, part, ui::kBad);
            ey += kLine;
        }
    } else if (e != nullptr) {
        // A bad recipe: its mistakes by line, in place of the waveform; silent until fixed.
        float ey = by + 4.0f;
        ui::text(r, bx + 4.0f, ey, "MISTAKES (SILENT UNTIL FIXED):", ui::kBad);
        ey += kLine;
        std::size_t told = 0;
        for (const RecipeError& err : e->parse.errors) {
            for (const std::string& part :
                 ui::wrap("LINE " + std::to_string(err.line) + ": " + err.message, wide - 1)) {
                if (ey + kLine > by + bh - kLine) {
                    break;
                }
                ui::text(r, bx + 4.0f, ey, part, ui::kText);
                ey += kLine;
            }
            if (ey + kLine > by + bh - kLine) {
                break;
            }
            ++told;
        }
        if (told < e->parse.errors.size()) {
            ui::text(r, bx + 4.0f, by + bh - kLine,
                     "AND " + std::to_string(e->parse.errors.size() - told) + " MORE (SEE THE LOG)",
                     ui::kDim);
        }
    }
    // How it plays.
    y = by + bh + 6.0f;
    const float cut_hz = muffle_hz(1.0f, 0.0f, p);
    say(muffle_ ? "MUFFLE: ON, " + fixed(cut_hz, 0) + " HZ" : "MUFFLE: OFF",
        muffle_ ? ui::kWarn : ui::kText);
    if (e != nullptr && e->parse.recipe.loop) {
        const float rpm = throttle_pitch(static_cast<float>(throttle_) / 100.0f) * kRecipeRpm;
        say("THROTTLE " + std::to_string(throttle_) + "%: " + fixed(rpm, 0) + " RPM, PITCH X" +
                fixed(rpm / kRecipeRpm, 2),
            ui::kText);
    }
    if (fly_) {
        say("FLY-BY: " + fixed(fly_s_, 1) + " OF " + fixed(kFlyBySeconds, 1) + " S", ui::kGood);
    } else if (playing_) {
        say(loop_ ? "PLAYING (ENTER STOPS IT)" : "PLAYING", ui::kGood);
    } else {
        say("NOT PLAYING", ui::kDim);
    }
    say("MASTER " + std::to_string(s.master_volume) + "  EFFECTS " +
            std::to_string(s.effects_volume) + "  MUSIC " + std::to_string(s.music_volume),
        ui::kDim);
    say(std::string("QUIET IN BACKGROUND: ") + (s.quiet_in_background ? "ON" : "OFF"), ui::kDim);
    if (!has_audio) {
        say("NO AUDIO DEVICE OPEN: NOTHING PLAYS", ui::kWarn);
    }

    // The keys, as the menus show theirs (Navigation Tips).
    if (ui::tips()) {
        const std::vector<std::string> keys = hints();
        ui::centred(r, 0.0f, w, h - 22.0f, keys[0], ui::kDim);
        ui::centred(r, 0.0f, w, h - 12.0f, keys[1], ui::kDim);
    }
}

} // namespace wof::game
