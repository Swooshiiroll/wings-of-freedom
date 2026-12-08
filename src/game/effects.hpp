#pragma once

#include <SDL3/SDL.h>

#include <cstdint>
#include <unordered_map>
#include <vector>

#include "core/blast_fx.hpp"
#include "core/camera.hpp"
#include "core/canvas.hpp"
#include "core/crater.hpp"
#include "core/view_xf.hpp"
#include "core/weapons.hpp"
#include "core/wreck_fx.hpp"
#include "core/wreck_site.hpp"

namespace wof::game {

// Things drawn from the simulation's events (design/flight.md, Weapons and Damage): dust puffs
// where rounds hit the ground, bomb blasts (a pixel fireball and smoke column,
// design/bomb_effects.md) and the craters they leave, crash sites (a wreck, its drag path, burnt
// patch and bits, its fire, charring and smoke column, design/crash_sites.md) and their impact,
// a fireball where a plane ends in the air (a safety net: since #239 a collision breaks a plane
// and it falls to a crash site, so nothing lost ends above the ground), sparks where rounds strike
// a plane, and the smoke and fuel spray trailing a damaged one. They age with the simulation's
// ticks, so screenshots are repeatable. Craters and crash sites stay for the sortie; the rest is
// short-lived.
class Effects {
  public:
    static constexpr float kPuffS = 0.25f;
    static constexpr float kBoomS = 0.5f;
    static constexpr float kSmokeS = 1.7f;
    static constexpr float kSprayS = 0.5f;
    static constexpr float kSparkS = 0.12f;
    static constexpr float kFlakS = 1.4f; // a heavy burst's black cloud

    enum class Trail : std::uint8_t { Grey, Black, Spray };

    // Starts the effects for a tick's events: puffs, blasts, and sparks on planes hit.
    // `blast_radius_u` sizes the bomb explosions; each leaves a crater, at most `crater_max` at
    // once (the oldest fade away).
    void add(const std::vector<Event>& events, float blast_radius_u, int crater_max);

    // One puff of smoke or fuel spray left behind at (x, y, z); `strength` (0..1) makes it
    // bigger and thicker.
    void trail(float x, float y, float z, Trail kind, float strength = 0.5f);

    // A plane that hit the ground (design/crash_sites.md): its crash site, which stays for the
    // sortie (at most `most` at once: past that the oldest fade away), and the impact, the bombs'
    // pixel blast sized by the plane (crash_blast_radius), going off over the middle of the
    // wreck's body, with its view shake. No crater. The site's pictures are worked out here, once;
    // their textures are made when it's first drawn.
    void crash(const CrashSite& site, int most);
    // A site with no impact (--wrecks).
    void place_wreck(const CrashSite& site, int most);

    // A fireball at (x, y, z): a plane lost in the air, kept as a safety net (since #239 a
    // collision breaks a plane and it falls; one that hits the ground leaves a crash site:
    // crash()).
    void explode(float x, float y, float z, float size);

    // Ages everything by dt, dropping what's finished.
    void tick(float dt);

    void clear();

    // Frees the crater and crash-site textures: before the renderer is destroyed.
    void release() noexcept;

    // The jolt the view gets from the blasts (bombs and crashes) going off near a plane at
    // (x, y, z): the biggest of them, a pixel or two for a third of a second (core/blast_fx.hpp).
    // `tick` alternates it.
    [[nodiscard]] ShakePx shake(float x, float y, float z, std::uint32_t tick) const;

    // What lies on the ground, under everything else: the crash sites' burnt patches and furrows,
    // the craters, then the wrecks and their bits, back to front. It all shrinks with the ground as
    // you climb (the one smooth-scaling exception, design/planes.md). Each wreck blackens with its
    // age over the fire's `fx.fire_s` (look.wreck_*): its picture is baked again a step at a time
    // (wreck_char_step), at most kCharBakesPerFrame of them a frame, and only for sites on screen.
    void draw_ground(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const;

    // The sortie's crash sites.
    [[nodiscard]] const WreckField& wrecks() const noexcept { return wrecks_; }

    // Dust puffs, the crash sites' smoke columns and fires (timed by `fx`), the smoke and spray
    // ribbons, then the blasts, sparks and explosions.
    void draw_air(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const;

    // How many charred wreck pictures draw_ground bakes at most in a frame: a step every 2.5 s for
    // up to 30 sites is 12 a second, so two a frame keep up at 60 frames a second with room to
    // spare, and no frame bakes many when several sites step at once.
    static constexpr int kCharBakesPerFrame = 2;

  private:
    struct Mark {
        float x = 0.0f;
        float y = 0.0f;
        float age = 0.0f;
        float size = 0.0f;
        float z = 0.0f;
        Trail kind = Trail::Grey;
        float strength = 0.5f;
    };
    std::vector<Mark> puffs_;
    std::vector<Mark> booms_;
    std::vector<Mark> smoke_;
    std::vector<Mark> sparks_;
    std::vector<Mark> flak_;
    CraterField craters_; // a sortie's bomb craters, which stay
    struct CraterTexture {
        SDL_Texture* texture = nullptr;
        int w = 0;
        int h = 0;
    };
    // The crater pictures as textures, by seed and radius; they shrink with the ground.
    mutable std::unordered_map<std::uint64_t, CraterTexture> crater_textures_;
    [[nodiscard]] const CraterTexture& crater_texture(SDL_Renderer* r, const Crater& c) const;

    WreckField wrecks_; // a sortie's crash sites, which stay
    // A site's two layers (core/wreck_site.hpp, SitePictures): worked out when it lands, made into
    // textures when it's first drawn (and the two pictures let go, keeping what it burns from), by
    // its id. Both are w x h with the wreck's origin at (origin_x, origin_y), drawn at the same
    // place and scale. The wreck layer is baked at char step `char_step` (the pictures' is 0).
    struct SiteArt {
        SitePictures pictures;
        SDL_Texture* ground = nullptr;
        SDL_Texture* wreck = nullptr;
        int w = 0;
        int h = 0;
        int origin_x = 0;
        int origin_y = 0;
        int char_step = 0;
    };
    mutable std::unordered_map<std::uint32_t, SiteArt> site_art_;
    // The site's art with its textures made (from its pictures, worked out again if they've gone).
    // Textures made now come already charred to char step `step`, so no site is shown in its paint
    // while it waits its turn for a bake.
    SiteArt& site_art(SDL_Renderer* r, const CrashSite& s, int step) const;
    // Bakes the site's wreck layer again at char step `step` (wreck_char_at_step) into its texture.
    void char_site(SiteArt& art, const CrashSite& s, int step) const;
    // Where a site's layers lie on screen this frame: their top-left on a whole pixel like a
    // crater's, so they line up at every scale; `scale` is the ground's.
    [[nodiscard]] static SDL_FRect site_rect(const SiteArt& art, const CrashSite& s,
                                             const ViewXf& xf, float scale) noexcept;
    // Adds a site and its art; with `blast`, its impact too.
    void add_site(const CrashSite& site, int most, bool blast);
    // Frees the art of the sites the field has dropped.
    void drop_gone_sites() noexcept;
    // The crash sites' smoke and fire (core/wreck_fx.hpp), as the crash sheet draws them: each
    // site's column, then its flames, from the back forward, painted into one canvas the size of
    // the view and drawn over in one go. A volume, at the model height scale like the blasts, its
    // dither fixed to the site's own ground point so it doesn't shimmer as the view moves.
    void draw_site_air(SDL_Renderer* r, const ViewXf& xf, const WreckFxParams& fx) const;
    mutable Canvas site_air_{1, 1};
    mutable SDL_Texture* site_air_texture_ = nullptr;

    // A bomb's blast, drawn from core/blast_fx by its age.
    struct Burst {
        float x = 0.0f;
        float y = 0.0f;
        float age = 0.0f;
        float radius = 0.0f;
        std::uint32_t seed = 0;
    };
    std::vector<Burst> blasts_;
    std::uint32_t fired_ = 0; // blasts so far: seeds each one's look, so a shot repeats
    // Each blast is painted here first so what lies over what is settled, then filled by colour.
    mutable Canvas scratch_{256, 256};

    // The smoke and fuel spray, as dithered ribbons (core/dither.hpp).
    void draw_ribbons(SDL_Renderer* r, const ViewXf& xf) const;
    void draw_blasts(SDL_Renderer* r, const ViewXf& xf) const;
};

// A filled circle of `radius` u on the ground (an ellipse on screen), centred on (x, y) at height
// z.
void fill_ground_disc(SDL_Renderer* r, const ViewXf& xf, float x, float y, float z, float radius,
                      SDL_FColor colour);

// The outline of the same circle.
void ground_ring(SDL_Renderer* r, const ViewXf& xf, float x, float y, float z, float radius,
                 SDL_FColor colour);

} // namespace wof::game
