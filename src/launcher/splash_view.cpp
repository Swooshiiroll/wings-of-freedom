#include "launcher/splash_view.hpp"

#include <cmath>
#include <string>

#include "game/ui_draw.hpp"

namespace wof::launcher {

using namespace game::ui;

void draw_splash(SDL_Renderer* r, const LauncherSplash& s, SDL_Texture* icon) {
    colour(r, kBackground);
    SDL_RenderClear(r);
    SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
    if (icon != nullptr) {
        const SDL_FRect at{kSplashIcon.x, kSplashIcon.y, kSplashIcon.w, kSplashIcon.h};
        SDL_RenderTexture(r, icon, nullptr, &at);
    }
    text(r, kSplashTitleX, kSplashTitleY, "WINGS OF FREEDOM", kTitle);
    text(r, kSplashTitleX, kSplashTitleY + 12.0f, "LAUNCHER " + s.version, kDim);

    text(r, kSplashMargin, kSplashStatusY, splash_status(s), kText);
    const SDL_FRect bar{kSplashBar.x, kSplashBar.y, kSplashBar.w, kSplashBar.h};
    frame(r, bar, kDim);
    const float inner = bar.w - 4.0f;
    if (s.step == SplashStep::Checking) {
        // No size to show yet: a block sliding to and fro.
        constexpr float kBlock = 32.0f;
        constexpr float kPeriod = 1.6f; // seconds there and back
        const float t = std::fmod(s.seconds, kPeriod) / kPeriod;
        const float along = t < 0.5f ? t * 2.0f : (1.0f - t) * 2.0f;
        fill(r, {bar.x + 2.0f + std::floor((inner - kBlock) * along), bar.y + 2.0f, kBlock, 4.0f},
             kTitle);
    } else {
        fill(r, {bar.x + 2.0f, bar.y + 2.0f, std::floor(inner * s.progress), 4.0f}, kTitle);
    }
    if (!s.detail.empty()) {
        text(r, kSplashMargin, kSplashDetailY, s.detail, kDim);
    }
    button(r, {kSplashSkip.x, kSplashSkip.y, kSplashSkip.w, kSplashSkip.h}, "SKIP", s.skip_lit,
           splash_can_skip(s));
}

} // namespace wof::launcher
