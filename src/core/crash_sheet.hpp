#pragma once

#include <string>
#include <vector>

#include "core/canvas.hpp"
#include "core/raster.hpp"
#include "core/wreck.hpp"

namespace wof {

// The mock-up picture of the crash sites (design/crash_sites.md), saved by `--crash-sheet`: on
// pasture green, drawn at 1x by the real baker and enlarged so the pixels can be judged. No SDL.
//
// The sheet is a stack of sections, top to bottom, each a titled picture of its own:
// crash_sheet() lays out crash_sheet_sections() with compose_crash_sheet(). To add sections (the
// burnt patch, the fire, the smoke, the impact frames), write a function returning them, using the
// helpers below (a section is usually a cell_grid of 1x pictures), and append its sections in
// crash_sheet_sections(), after wreck_sections(). Nothing else needs to change.

struct CrashSection {
    std::string title; // drawn above it, in the pixel font
    Canvas canvas;     // its picture, drawn on the sheet's dark back
};

// The wrecks (#237): every plane's wreck in the three looks (a scrap pile, torn up, scratched up),
// with its torn-off parts and bits along its drag path (fighters, then bombers); a fighter and a
// bomber in each look from several seeds; the bits and the path by crash angle; a fighter and a
// bomber with a wing and with the tail lost in the air; charring from 0 to 100 percent in each
// look; and a fighter in each look at four headings.
[[nodiscard]] std::vector<CrashSection> wreck_sections();

// What goes on around a wreck (#238, core/wreck_fx.hpp; in crash_sheet_fx.cpp): the burnt patch
// under a fighter's and a bomber's wreck in the three looks; the drag path's furrow alone and
// under its wreck and bits; the fire over its two minutes (and a plane that burned in the air
// first); the smoke over its five; the impact frame by frame; and the whole site at several ages.
[[nodiscard]] std::vector<CrashSection> wreck_fx_sections();

// Every section, in order.
[[nodiscard]] std::vector<CrashSection> crash_sheet_sections();

// The sections stacked into one picture, each under its title, on the dark back.
[[nodiscard]] Canvas compose_crash_sheet(const std::vector<CrashSection>& sections);

// The whole sheet: compose_crash_sheet(crash_sheet_sections()).
[[nodiscard]] Canvas crash_sheet();

// --- Helpers for the sections ------------------------------------------------------------------

inline constexpr Colour kCrashGround = rgb(98, 140, 70); // pasture green, as on the bomb sheet
inline constexpr Colour kCrashBack = rgb(24, 26, 22);
inline constexpr Colour kCrashInk = rgb(236, 232, 204);
inline constexpr Colour kCrashDim = rgb(150, 150, 130);
inline constexpr int kCrashZoom = 3; // how many times the 1x pixels are enlarged

// A clear 1x picture, w x h.
[[nodiscard]] Picture clear_picture(int w, int h);
// A baked sprite's drawn pixels copied into a 1x picture with the sprite's top-left at (x, y).
void paste(Picture& onto, const Sprite& s, int x, int y);
// The picture cut down to its drawn pixels and `margin` clear pixels around them.
[[nodiscard]] Picture cropped(const Picture& p, int margin);
// A 1x picture enlarged k times with its top-left at (x, y); its clear pixels leave what's there.
void blit_enlarged(Canvas& c, const Picture& p, int x, int y, int k);

// Whether wreck_picture draws a thin dark guide along a drag path's centreline, to check that the
// path, the torn-off parts and the bits line up. Off on the owner's sheet: the furrow itself is
// wof-texture's to draw on the ground.
inline constexpr bool kShowPathGuide = false;
inline constexpr Colour kPathGuide = rgb(52, 70, 38);

// A wreck at 1x, cropped: its bits first (outlined_bit says which get the outline), then
// the wreck drawn from `blocks` (its own, or char_model's), turned to `heading_deg`. With `path`,
// the picture has room for all of it, and with kShowPathGuide its centreline is drawn under all.
[[nodiscard]] Picture wreck_picture(const std::vector<Block>& blocks,
                                    const std::vector<WreckBit>& bits, float heading_deg,
                                    const DragPath* path = nullptr);

// A grid of 1x pictures on the ground, enlarged kCrashZoom times: a row per CrashRow, its label
// above it, its cells left to right with each caption below. A row's cells share its height.
struct CrashCell {
    Picture art;
    std::string caption;
};
struct CrashRow {
    std::string label;
    std::vector<CrashCell> cells;
};
[[nodiscard]] Canvas cell_grid(const std::vector<CrashRow>& rows);

} // namespace wof
