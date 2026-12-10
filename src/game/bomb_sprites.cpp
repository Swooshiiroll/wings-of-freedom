#include "game/bomb_sprites.hpp"

#include <algorithm>
#include <cmath>

#include "core/bomb_model.hpp"
#include "core/iso.hpp"
#include "core/raster.hpp"

namespace wof::game {
namespace {

constexpr std::size_t kMostCached = 1500; // every pose of a handful of weights is far fewer

// Bombs differ in weight by their tier; one sprite per whole pound is plenty.
[[nodiscard]] std::uint64_t key_of(Nation nation, int weight_lb, int step,
                                   const BombPoseKey& pose) {
    std::uint64_t k = static_cast<std::uint64_t>(nation);
    k = k * 4096u + static_cast<std::uint64_t>(std::clamp(weight_lb, 1, 4095));
    k = k * 16u + static_cast<std::uint64_t>(std::clamp(step, 0, 15));
    k = k * 64u + static_cast<std::uint64_t>(pose.heading);
    k = k * 64u + static_cast<std::uint64_t>(pose.pitch);
    return k;
}

} // namespace

BombSprites::~BombSprites() {
    clear();
}

void BombSprites::clear() noexcept {
    for (auto& [key, e] : textures_) {
        if (e.texture != nullptr) {
            SDL_DestroyTexture(e.texture);
        }
    }
    textures_.clear();
}

void BombSprites::draw(SDL_Renderer* r, const Bomb& b, Nation nation, const ViewXf& xf,
                       float radius_100lb_u, float px_100lb, float min_px) {
    if (px_100lb != px_ || min_px != min_px_) {
        clear(); // the look changed: bake again at the new size
        px_ = px_100lb;
        min_px_ = min_px;
    }
    const int step = size_step(xf.scale_at(b.z));
    const int weight = static_cast<int>(std::lround(bomb_weight_lb(b.radius_u, radius_100lb_u)));
    const BombPoseKey pose = bomb_pose_key(bomb_pose(b.vx, b.vy, b.vz));
    const std::uint64_t key = key_of(nation, weight, step, pose);
    auto found = textures_.find(key);
    if (found == textures_.end()) {
        if (textures_.size() >= kMostCached) {
            clear();
        }
        const float scale = static_cast<float>(step) / static_cast<float>(kFullSizeStep);
        // Its size at this step, but never too small to see (#305). The baker is told the share it
        // really has, which the floor can raise above the step's.
        const auto lb = static_cast<float>(weight);
        const float px = bomb_px_at(lb, px_100lb, min_px, scale);
        const std::vector<Block> model = bomb_model(nation, lb, px);
        const int cell = bomb_cell_px(model);
        const float mid = static_cast<float>(cell) * 0.5f;
        const Sprite s = render_model(model, bomb_pose_of(pose), cell, cell, mid, mid, kAllParts,
                                      {}, {}, bomb_drawn(px / px_100lb));
        Entry e;
        e.cell = cell;
        e.texture =
            SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, cell, cell);
        if (e.texture != nullptr) {
            SDL_UpdateTexture(e.texture, nullptr, s.pixels.data(), cell * 4);
            SDL_SetTextureScaleMode(e.texture, SDL_SCALEMODE_NEAREST);
            SDL_SetTextureBlendMode(e.texture, SDL_BLENDMODE_BLEND);
        }
        found = textures_.emplace(key, e).first;
    }
    const Entry& e = found->second;
    if (e.texture == nullptr) {
        return;
    }
    const ScreenPt at = xf.at(b.x, b.y, b.z);
    const auto size = static_cast<float>(e.cell);
    const SDL_FRect dst{std::round(at.x - size * 0.5f), std::round(at.y - size * 0.5f), size, size};
    SDL_RenderTexture(r, e.texture, nullptr, &dst);
}

} // namespace wof::game
