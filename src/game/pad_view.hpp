#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "core/pad_icons.hpp"
#include "core/settings.hpp"

namespace wof::game {

// Pad prompts and the Controller page's drawing (design/controller.md).

// Words in the menus' font with pad buttons among them (pad_token), centred on `cx`.
void prompt_centred(SDL_Renderer* r, float cx, float y, const std::string& words, PadFamily f,
                    SDL_Color c);

struct ControllerRow {
    std::string label;
    std::string value; // a setting's, or ""
    int button = -1;   // an action's PadButton
};

struct ControllerPage {
    PadModel model = PadModel::Xbox;
    std::vector<ControllerRow> rows;
    int lit = 0;
    bool capturing = false;                      // waiting for a button
    PadBindings buttons = default_pad_buttons(); // for the picture's words
    bool tabs = false;    // the Controls page's tab (#358): its tabs, drawn over it, are the title
    bool on_tabs = false; // the cursor on the tabs
    StickLayout layout = StickLayout::Classic; // the sticks' captions (#399)
    bool combined_fire = false;                // both fire buttons' words are ALL GUNS (#444)
    std::string row_hint; // the lit row's hint, in place of the keys; "" for the keys
};

void draw_controller_page(SDL_Renderer* r, const ControllerPage& page, int view_w, int view_h);
void draw_pad_offer(SDL_Renderer* r, PadFamily f, const std::string& pad, int view_w, int view_h);

} // namespace wof::game
