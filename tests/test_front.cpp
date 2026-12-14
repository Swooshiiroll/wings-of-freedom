#include "core/front.hpp"

#include <string>

#include <doctest/doctest.h>

#include "core/settings.hpp"

using namespace wof;

TEST_CASE("The title: Singleplayer, Multiplayer, Options and Quit (#310, #338)") {
    Front f;
    CHECK(front_rows(f.page) == kTitleRows);
    CHECK(kTitleRows == 4);
    CHECK(front_enabled(f.page, kTitleMultiplayer)); // lit with its menus (#338)
    front_move(f, 1);
    CHECK(f.row == kTitleMultiplayer);
    CHECK(front_select(f) == FrontAction::Multiplayer);
    CHECK(f.page == FrontPage::Title); // its screens are its own (core/mp_front.hpp)
    front_move(f, -1);
    CHECK(f.row == kTitleSingle);
    front_move(f, -1); // round to Quit
    CHECK(f.row == kTitleQuit);
    CHECK(front_select(f) == FrontAction::Exit);
    front_point(f, kTitleMultiplayer);
    CHECK(f.row == kTitleMultiplayer);
    front_point(f, kTitleOptions);
    CHECK(front_select(f) == FrontAction::Options);
    CHECK(front_back(f) == FrontAction::None); // Esc does nothing on the title
    CHECK(f.page == FrontPage::Title);
}

TEST_CASE("Singleplayer opens Save Selection; its Esc goes back to the title (design/saves.md)") {
    Front f;
    CHECK(front_select(f) == FrontAction::Slots);
    CHECK(f.page == FrontPage::Slots);
    CHECK(front_rows(f.page) == 0); // the slot list has its own model
    front_move(f, 1);               // and nothing moves here
    CHECK(front_back(f) == FrontAction::None);
    CHECK(f.page == FrontPage::Title);
    CHECK(f.row == kTitleSingle);
}

TEST_CASE("The Singleplayer Menu: Campaign, Training, Hangar, Options and Quit (#310)") {
    Front f = single_menu(); // a save was chosen
    CHECK(f.page == FrontPage::Single);
    CHECK(front_rows(f.page) == kSingleRows);
    for (int row = 0; row < kSingleRows; ++row) {
        CHECK(front_enabled(f.page, row));
    }
    front_point(f, kSingleTraining);
    CHECK(front_select(f) == FrontAction::Training);
    front_point(f, kSingleHangar);
    CHECK(front_select(f) == FrontAction::Hangar);
    front_point(f, kSingleOptions);
    CHECK(front_select(f) == FrontAction::Options);
    CHECK(f.page == FrontPage::Single);
    // Campaign opens the Campaign Menu.
    front_point(f, kSingleCampaign);
    CHECK(front_select(f) == FrontAction::None);
    CHECK(f.page == FrontPage::Modes);
    // Quit goes to the title, out of the save.
    f = single_menu();
    front_point(f, kSingleQuit);
    CHECK(front_select(f) == FrontAction::Title);
    CHECK(f.page == FrontPage::Title);
    CHECK(f.row == kTitleSingle);
    // Esc goes back to Save Selection.
    f = single_menu();
    CHECK(front_back(f) == FrontAction::Slots);
    CHECK(f.page == FrontPage::Slots);
}

TEST_CASE("The Campaign Menu: Escalation flies; Back and Esc return to the Singleplayer Menu") {
    Front f{FrontPage::Modes, kModeEscalation};
    CHECK(front_select(f) == FrontAction::Escalation);
    front_move(f, 1);
    CHECK(front_select(f) == FrontAction::None);
    CHECK(f.page == FrontPage::Single);
    f = {FrontPage::Modes, kModeEscalation};
    CHECK(front_back(f) == FrontAction::None);
    CHECK(f.page == FrontPage::Single);
}

TEST_CASE("The front rows sit inside the view where the mouse finds them") {
    for (const FrontPage page : {FrontPage::Title, FrontPage::Single, FrontPage::Modes}) {
        const FrontLayout l = front_layout(page, 480, 270);
        for (int row = 0; row < front_rows(page); ++row) {
            const float y = l.y + (static_cast<float>(row) + 0.5f) * l.row_h;
            CHECK(y < 250.0f);
            CHECK(front_row_at(page, 480, 270, 240.0f, y) == row);
        }
        CHECK(front_row_at(page, 480, 270, 2.0f, l.y + 1.0f) == -1);
    }
}

TEST_CASE("The nation chosen is remembered") {
    Settings s;
    s.nation = Nation::Germany;
    Settings back;
    std::string errors;
    CHECK(from_settings(to_settings(s), back, errors));
    CHECK(back.nation == Nation::Germany);
    CHECK_FALSE(from_settings("nation = fr", back, errors));
}
