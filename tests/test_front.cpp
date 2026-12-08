#include "core/front.hpp"

#include <string>

#include <doctest/doctest.h>

#include "core/settings.hpp"

using namespace wof;

TEST_CASE("The title's choices; the darkened multiplayer is never lit or chosen") {
    Front f;
    CHECK(front_rows(f.page) == kTitleRows);
    CHECK_FALSE(front_enabled(f.page, kTitleMultiplayer));
    front_move(f, 1);
    CHECK(f.row == kTitleTraining); // past multiplayer
    front_move(f, -1);
    CHECK(f.row == kTitleCampaign);
    front_move(f, -1); // round to Exit
    CHECK(f.row == kTitleExit);
    CHECK(front_select(f) == FrontAction::Exit);
    front_point(f, kTitleMultiplayer);
    CHECK(f.row == kTitleExit);
    front_point(f, kTitleOptions);
    CHECK(front_select(f) == FrontAction::Options);
    front_point(f, kTitleTraining);
    CHECK(front_select(f) == FrontAction::Training);
    CHECK(front_back(f) == FrontAction::None); // Esc does nothing on the title
    CHECK(f.page == FrontPage::Title);
}

TEST_CASE("Campaign opens the save slots; their Esc goes back to the title (design/saves.md)") {
    Front f;
    CHECK(front_select(f) == FrontAction::Slots);
    CHECK(f.page == FrontPage::Slots);
    CHECK(front_rows(f.page) == 0); // the slot list has its own model
    front_move(f, 1);               // and nothing moves here
    CHECK(front_back(f) == FrontAction::None);
    CHECK(f.page == FrontPage::Title);
    CHECK(f.row == kTitleCampaign);
}

TEST_CASE("The campaign's modes: Escalation flies; Back and Esc return to the slots") {
    Front f{FrontPage::Modes, kModeEscalation}; // a slot was chosen
    CHECK(front_select(f) == FrontAction::Escalation);
    front_move(f, 1);
    CHECK(front_select(f) == FrontAction::Slots);
    CHECK(f.page == FrontPage::Slots);
    f = {FrontPage::Modes, kModeEscalation};
    CHECK(front_back(f) == FrontAction::Slots);
    CHECK(f.page == FrontPage::Slots);
}

TEST_CASE("The front rows sit inside the view where the mouse finds them") {
    for (const FrontPage page : {FrontPage::Title, FrontPage::Modes}) {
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
