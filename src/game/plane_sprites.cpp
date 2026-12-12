#include "game/plane_sprites.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

#include "core/damage.hpp"
#include "core/fighter.hpp"
#include "core/iso.hpp"
#include "core/raster.hpp"

namespace wof::game {
namespace {

constexpr float kBakedBankDeg = 30.0f;
// Rolling shows a pose every this many degrees, so each lasts as long as the next. The atlas holds
// level and +-30; the rest are drawn pose by pose.
constexpr float kRollStepDeg = 15.0f;
constexpr int kRollSteps = 6; // either way

[[nodiscard]] int roll_step(float bank_deg) noexcept {
    return std::clamp(static_cast<int>(std::lround(bank_deg / kRollStepDeg)), -kRollSteps,
                      kRollSteps);
}

[[nodiscard]] bool in_atlas(float bank_deg) noexcept {
    const int step = roll_step(bank_deg);
    return step == 0 || step == 2 || step == -2;
}
constexpr std::size_t kMaxTumbles = 2048; // single poses kept at once

[[nodiscard]] constexpr int cell_px(ModelId id, int step) noexcept {
    return PlaneSprites::kCellPerStep * step * model_cells(id);
}

// Copies a cell's pixels into an atlas `atlas_w` wide.
void blit(const Sprite& s, std::vector<std::uint32_t>& atlas, int atlas_w, int column, int row) {
    for (int y = 0; y < s.h; ++y) {
        for (int x = 0; x < s.w; ++x) {
            const auto ax = static_cast<std::size_t>(column * s.w + x);
            const auto ay = static_cast<std::size_t>(row * s.h + y);
            atlas[ay * static_cast<std::size_t>(atlas_w) + ax] = s.at(x, y);
        }
    }
}

SDL_Texture* upload(SDL_Renderer* r, const std::vector<std::uint32_t>& pixels, int w, int h) {
    SDL_Texture* t = SDL_CreateTexture(r, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (t == nullptr) {
        SDL_Log("plane atlas %dx%d failed: %s", w, h, SDL_GetError());
        return nullptr;
    }
    SDL_UpdateTexture(t, nullptr, pixels.data(), w * 4);
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_NEAREST);
    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
    return t;
}

} // namespace

PlaneSprites::~PlaneSprites() {
    shutdown();
}

void PlaneSprites::shutdown() {
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        quit_ = true;
        jobs_.clear();
    }
    wake_.notify_all();
    if (worker_.joinable()) {
        worker_.join();
    }
    for (auto& entry : atlases_) {
        if (entry.second.plane != nullptr) {
            SDL_DestroyTexture(entry.second.plane);
        }
        if (entry.second.shadow != nullptr) {
            SDL_DestroyTexture(entry.second.shadow);
        }
    }
    atlases_.clear();
    clear_tumbles();
    models_.clear();
    queued_.clear();
    done_.clear();
}

void PlaneSprites::clear_tumbles() noexcept {
    for (auto& [key, t] : tumbles_) {
        if (t != nullptr) {
            SDL_DestroyTexture(t);
        }
    }
    tumbles_.clear();
}

const std::vector<Block>& PlaneSprites::model_of(ModelId id, Look look) {
    auto found = models_.find({id, look});
    if (found == models_.end()) {
        found = models_.emplace(std::pair{id, look}, plane_model(id, look)).first;
    }
    return found->second;
}

SDL_Texture* PlaneSprites::posed(ModelId id, Look look, std::uint32_t parts, int step,
                                 const Body& b, bool shadow, WingWear wear, const BurnLook& burn) {
    // Going down, any way up; in control, the atlas's own poses.
    const bool falling = b.damage.going_down;
    // A falling plane's nose is drawn along the path as seen, not at its real dive.
    const TumbleKey tumbling =
        tumble_key({b.heading_deg, b.damage.nose_deg, b.bank_deg},
                   b.damage.fall == Fall::Tail ? kTumbleFlipStepDeg : kTumblePitchStepDeg);
    const Cell c = cell_of(b);
    const int a1 = falling ? tumbling.heading : c.column;
    const int a2 = falling ? tumbling.pitch : c.row;
    // The roll's step, either way (kRollSteps is level).
    const int lean = falling ? 0 : roll_step(b.bank_deg);
    const int a3 = falling ? tumbling.bank : lean + kRollSteps;
    std::uint64_t key = key_of(id, look, parts, step);
    key = key * 32u + static_cast<std::uint64_t>(wear.left * 4 + wear.right + (falling ? 16 : 0));
    key = key * 64u + static_cast<std::uint64_t>(a1);
    key = key * 128u + static_cast<std::uint64_t>(a2); // a falling plane's pitch runs to 71
    key = key * 64u + static_cast<std::uint64_t>(a3);
    key = key * 64u + (shadow ? 1u : 0u);
    // The fire: each engine unburnt, burning at a stage, or scorched, and the flames' frame.
    const auto stage = [](const EngineBurn& e) {
        return static_cast<std::uint64_t>(e.stage > 0 ? e.stage : e.scorch > 0 ? 4 + e.scorch : 0);
    };
    key = key * 512u + (stage(burn.engine[0]) * 9u + stage(burn.engine[1])) * kFlameFrames +
          (burn.burning() ? burn.frame : 0u);
    const auto found = tumbles_.find(key);
    if (found != tumbles_.end()) {
        return found->second;
    }
    if (tumbles_.size() >= kMaxTumbles) {
        clear_tumbles(); // the next frames draw what they need again
    }
    const int cell = cell_px(id, step);
    const float mid = static_cast<float>(cell) * 0.5f;
    const float scale = static_cast<float>(step) / kFullSizeStep;
    const std::vector<Block> model = scaled_model(model_of(id, look), scale);
    const Drawn drawn{.scale = scale};
    Pose pose = tumble_pose(tumbling);
    if (!falling) {
        pose = {static_cast<float>(c.column) * (360.0f / kHeadings),
                static_cast<float>(c.row / kBanks - kPitches / 2) * 10.0f,
                static_cast<float>(lean) * kRollStepDeg};
    }
    const Sprite s =
        shadow ? render_shadow(model, pose, cell, cell, mid, mid, parts, wear, drawn)
               : render_model(model, pose, cell, cell, mid, mid, parts, wear, burn, drawn);
    SDL_Texture* t = upload(renderer_, s.pixels, s.w, s.h);
    tumbles_.emplace(key, t);
    return t;
}

PlaneSprites::Pixels PlaneSprites::bake_pixels(ModelId id, Look look, std::uint32_t parts,
                                               int step) {
    const Uint64 start = SDL_GetTicksNS();
    const int cell = cell_px(id, step);
    const int atlas_w = cell * kColumns;
    const float scale = static_cast<float>(step) / kFullSizeStep;
    const std::vector<Block> model = scaled_model(plane_model(id, look), scale);
    const Drawn drawn{.scale = scale};
    const auto n = static_cast<std::size_t>(atlas_w) * static_cast<std::size_t>(cell * kRows);
    const bool with_shadow = step <= kFullSizeStep; // shadows lie below you: never bigger
    Pixels out;
    out.plane.assign(n, 0u);
    if (with_shadow) {
        out.shadow.assign(n, 0u);
    }
    const float mid = static_cast<float>(cell) * 0.5f;
    for (int h = 0; h < kColumns; ++h) {
        for (int p = 0; p < kPitches; ++p) {
            for (int b = 0; b < kBanks; ++b) {
                const Pose pose{static_cast<float>(h) * (360.0f / kHeadings),
                                static_cast<float>(p - kPitches / 2) * 10.0f,
                                static_cast<float>(b - 1) * kBakedBankDeg};
                const int row = p * kBanks + b;
                blit(render_model(model, pose, cell, cell, mid, mid, parts, {}, {}, drawn),
                     out.plane, atlas_w, h, row);
                if (with_shadow) {
                    blit(render_shadow(model, pose, cell, cell, mid, mid, parts, {}, drawn),
                         out.shadow, atlas_w, h, row);
                }
            }
        }
    }
    out.ms = static_cast<double>(SDL_GetTicksNS() - start) / 1e6;
    return out;
}

PlaneSprites::Atlas PlaneSprites::upload_atlas(const Pixels& pixels, ModelId id, int step) const {
    const int w = cell_px(id, step) * kColumns;
    const int h = cell_px(id, step) * kRows;
    Atlas a;
    a.plane = upload(renderer_, pixels.plane, w, h);
    if (!pixels.shadow.empty()) {
        a.shadow = upload(renderer_, pixels.shadow, w, h);
    }
    return a;
}

PlaneSprites::Atlas PlaneSprites::bake_now(const Job& job) {
    const Pixels pixels = bake_pixels(job.id, job.look, job.parts, job.step);
    const Atlas a = upload_atlas(pixels, job.id, job.step);
    atlases_[job.key] = a;
    queued_.erase(job.key);
    SDL_Log("plane sprites (model %d, look %d, parts 0x%02x, %d/8): baked in %.1f ms",
            static_cast<int>(job.id), static_cast<int>(job.look), job.parts, job.step, pixels.ms);
    if (job.step == kFullSizeStep && job.parts == kAllParts) {
        bake_ms_ = pixels.ms;
    }
    return a;
}

bool PlaneSprites::bake(ModelId id, Look look) {
    const Job full{key_of(id, look, kAllParts, kFullSizeStep), id, look, kAllParts, kFullSizeStep};
    const auto found = atlases_.find(full.key);
    const Atlas a = found != atlases_.end() ? found->second : bake_now(full);
    if (!in_line_) {
        for (int step = kMinSizeStep; step <= kMaxSizeStep; ++step) {
            request(Job{key_of(id, look, kAllParts, step), id, look, kAllParts, step}, false);
        }
    }
    return a.plane != nullptr && a.shadow != nullptr;
}

void PlaneSprites::queue(ModelId id, Look look) {
    if (!in_line_) {
        request(Job{key_of(id, look, kAllParts, kFullSizeStep), id, look, kAllParts, kFullSizeStep},
                false);
    }
}

void PlaneSprites::request(const Job& job, bool urgent) {
    if (atlases_.count(job.key) != 0) {
        return;
    }
    const bool already = !queued_.insert(job.key).second;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        const auto waiting = std::find_if(jobs_.begin(), jobs_.end(),
                                          [&](const Job& j) { return j.key == job.key; });
        if (already) {
            // Needed on screen: move it up. (Not found means it's being baked right now.)
            if (urgent && waiting != jobs_.end()) {
                const Job j = *waiting;
                jobs_.erase(waiting);
                jobs_.push_front(j);
            }
        } else if (urgent) {
            jobs_.push_front(job);
        } else {
            jobs_.push_back(job);
        }
    }
    wake_.notify_one();
    if (!worker_.joinable()) {
        worker_ = std::thread([this] { work(); });
    }
}

void PlaneSprites::work() {
    for (;;) {
        Job job;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            wake_.wait(lock, [this] { return quit_ || !jobs_.empty(); });
            if (quit_) {
                return;
            }
            job = jobs_.front();
            jobs_.pop_front();
        }
        Done done{job, bake_pixels(job.id, job.look, job.parts, job.step)};
        const std::lock_guard<std::mutex> lock(mutex_);
        done_.push_back(std::move(done));
    }
}

void PlaneSprites::pump() {
    Done done;
    {
        const std::lock_guard<std::mutex> lock(mutex_);
        if (done_.empty()) {
            return;
        }
        done = std::move(done_.front());
        done_.pop_front();
    }
    queued_.erase(done.job.key);
    if (atlases_.count(done.job.key) != 0) {
        return; // baked on this thread meanwhile
    }
    atlases_[done.job.key] = upload_atlas(done.pixels, done.job.id, done.job.step);
    SDL_Log("plane sprites (model %d, look %d, parts 0x%02x, %d/8): baked in %.1f ms in the "
            "background",
            static_cast<int>(done.job.id), static_cast<int>(done.job.look), done.job.parts,
            done.job.step, done.pixels.ms);
}

PlaneSprites::Found PlaneSprites::nearest(ModelId id, Look look, std::uint32_t parts, int step,
                                          bool shadow) const {
    for (const std::uint32_t p : {parts, static_cast<std::uint32_t>(kAllParts)}) {
        for (int d = 0; d <= kMaxSizeStep; ++d) {
            for (const int s : {step - d, step + d}) {
                if (s < kMinSizeStep || s > kMaxSizeStep) {
                    continue;
                }
                const auto it = atlases_.find(key_of(id, look, p, s));
                if (it == atlases_.end()) {
                    continue;
                }
                SDL_Texture* t = shadow ? it->second.shadow : it->second.plane;
                if (t != nullptr) {
                    return {t, s};
                }
            }
        }
    }
    return {};
}

PlaneSprites::Found PlaneSprites::find(ModelId id, Look look, std::uint32_t parts, int step,
                                       bool shadow) {
    const Job job{key_of(id, look, parts, step), id, look, parts, step};
    if (atlases_.count(job.key) == 0) {
        if (in_line_) {
            bake_now(job);
        } else {
            request(job, true);
        }
    }
    Found f = nearest(id, look, parts, step, shadow);
    if (f.texture == nullptr && !in_line_) {
        // Nothing of this model yet: bake its full size now (once).
        bake_now(
            Job{key_of(id, look, kAllParts, kFullSizeStep), id, look, kAllParts, kFullSizeStep});
        f = nearest(id, look, parts, step, shadow);
    }
    return f;
}

PlaneSprites::Cell PlaneSprites::cell_of(const Body& b) noexcept {
    const auto pitch = static_cast<int>(std::lround(b.pitch_deg / 10.0f)) + kPitches / 2;
    const int bank = b.bank_deg < -15.0f ? 0 : b.bank_deg > 15.0f ? 2 : 1;
    return {heading_index(b.heading_deg), std::clamp(pitch, 0, kPitches - 1) * kBanks + bank};
}

void PlaneSprites::draw(const Body& b, const ViewXf& xf, bool shadow, SDL_Color tint, bool flash,
                        WingWear wear, const BurnLook& burn) {
    // The plane is sized by its depth; its shadow lies on the ground, so it's sized with that.
    const float z = shadow ? 0.0f : b.z;
    int step = size_step(xf.scale_at(z));
    if (shadow) {
        step = std::min(step, kFullSizeStep);
    }
    const std::uint32_t parts = kAllParts & ~missing_parts(b);
    const ModelId model = plane_type(b.type).model;
    // A whole plane in control is in the atlas; going down it can be any way up, and holes in its
    // wings, or a roll between or past the atlas's, are drawn for it.
    Found f;
    SDL_FRect src{};
    const auto size = static_cast<float>(cell_px(model, step));
    const BurnLook fire = shadow ? BurnLook{} : burn;
    if (b.damage.going_down || wear.any() || fire.any() || !in_atlas(b.bank_deg)) {
        f = {posed(model, b.look, parts, step, b, shadow, wear, fire), step};
        src = {0.0f, 0.0f, size, size};
    } else {
        f = find(model, b.look, parts, step, shadow);
        const Cell c = cell_of(b);
        const auto src_cell = static_cast<float>(cell_px(model, f.step));
        src = {static_cast<float>(c.column) * src_cell, static_cast<float>(c.row) * src_cell,
               src_cell, src_cell};
    }
    if (f.texture == nullptr) {
        return;
    }
    const ScreenPt at = xf.at(b.x, b.y, z);
    const SDL_FRect dst{std::round(at.x - size * 0.5f), std::round(at.y - size * 0.5f), size, size};
    SDL_SetTextureColorMod(f.texture, tint.r, tint.g, tint.b);
    SDL_RenderTexture(renderer_, f.texture, &src, &dst);
    if (flash && !shadow) {
        // A hit: the same sprite again, added on top, so it glows.
        SDL_SetTextureBlendMode(f.texture, SDL_BLENDMODE_ADD);
        SDL_SetTextureColorMod(f.texture, 255, 255, 255);
        SDL_RenderTexture(renderer_, f.texture, &src, &dst);
        SDL_SetTextureBlendMode(f.texture, SDL_BLENDMODE_BLEND);
    }
    SDL_SetTextureColorMod(f.texture, 255, 255, 255);
}

bool PlaneSprites::save_views(const char* path, ModelId id, const ViewsLayout& layout, Look look) {
    Sprite sheet = model_views(plane_model(id, look), layout);
    SDL_Surface* s = SDL_CreateSurfaceFrom(sheet.w, sheet.h, SDL_PIXELFORMAT_ARGB8888,
                                           sheet.pixels.data(), sheet.w * 4);
    if (s == nullptr) {
        SDL_Log("model views surface failed: %s", SDL_GetError());
        return false;
    }
    const bool ok = SDL_SavePNG(s, path);
    if (ok) {
        SDL_Log("saved %s (%dx%d, %d px per u)", path, sheet.w, sheet.h, layout.px_per_u);
    } else {
        SDL_Log("saving %s failed: %s", path, SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok;
}

bool PlaneSprites::save_sheet(const char* path, ModelId id, int step, std::uint32_t parts,
                              Look look) {
    const int s_step = std::clamp(step, kMinSizeStep, kMaxSizeStep);
    std::vector<std::uint32_t> sheet = bake_pixels(id, look, parts, s_step).plane;
    for (std::uint32_t& px : sheet) {
        if ((px >> 24u) == 0u) {
            px = 0xff628c46u; // pasture green, to judge how the plane reads on the ground
        }
    }
    const int w = cell_px(id, s_step) * kColumns;
    const int h = cell_px(id, s_step) * kRows;
    SDL_Surface* s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ARGB8888, sheet.data(), w * 4);
    if (s == nullptr) {
        SDL_Log("sprite sheet surface failed: %s", SDL_GetError());
        return false;
    }
    const bool ok = SDL_SavePNG(s, path);
    if (ok) {
        SDL_Log("saved %s (%dx%d)", path, w, h);
    } else {
        SDL_Log("saving %s failed: %s", path, SDL_GetError());
    }
    SDL_DestroySurface(s);
    return ok;
}

} // namespace wof::game
