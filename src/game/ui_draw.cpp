#include "game/ui_draw.hpp"

#include <cmath>

namespace wof::game::ui {

void colour(SDL_Renderer* r, SDL_Color c) {
    SDL_SetRenderDrawColor(r, c.r, c.g, c.b, c.a);
}

float width_of(std::string_view s) noexcept {
    return static_cast<float>(s.size()) * kGlyph;
}

void text(SDL_Renderer* r, float x, float y, const std::string& s, SDL_Color c) {
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x), std::floor(y), s.c_str());
}

void text_right(SDL_Renderer* r, float right, float y, const std::string& s, SDL_Color c) {
    text(r, right - width_of(s), y, s, c);
}

void centred(SDL_Renderer* r, float left, float w, float y, const std::string& s, SDL_Color c,
             float size) {
    const float x = std::floor(left + (w - width_of(s) * size) * 0.5f);
    float sx = 1.0f;
    float sy = 1.0f;
    SDL_GetRenderScale(r, &sx, &sy);
    SDL_SetRenderScale(r, sx * size, sy * size);
    colour(r, c);
    SDL_RenderDebugText(r, std::floor(x / size), std::floor(y / size), s.c_str());
    SDL_SetRenderScale(r, sx, sy);
}

void fill(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderFillRect(r, &box);
}

void frame(SDL_Renderer* r, SDL_FRect box, SDL_Color c) {
    colour(r, c);
    SDL_RenderRect(r, &box);
}

void button(SDL_Renderer* r, SDL_FRect box, const std::string& label, bool lit, bool enabled) {
    fill(r, box, lit ? SDL_Color{255, 220, 120, 70} : SDL_Color{255, 255, 255, 14});
    frame(r, box, lit ? kTitle : enabled ? kDim : kOff);
    centred(r, box.x, box.w, box.y + std::floor((box.h - kGlyph) * 0.5f), label,
            lit       ? kTitle
            : enabled ? kText
                      : kOff);
}

std::vector<std::string> wrap(const std::string& s, std::size_t chars) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t at = 0;
    while (at < s.size()) {
        const std::size_t space = s.find(' ', at);
        const std::string word =
            s.substr(at, space == std::string::npos ? std::string::npos : space - at);
        at = space == std::string::npos ? s.size() : space + 1;
        if (!line.empty() && line.size() + 1 + word.size() > chars) {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

} // namespace wof::game::ui
