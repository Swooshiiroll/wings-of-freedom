#include "core/unlocks.hpp"

#include <ostream>
#include <string>

#include <doctest/doctest.h>

#include "core/progress.hpp"

using namespace wof;

TEST_CASE("The goals come from the plane's rank: 5 + rank kills, wave 4 + rank (#290)") {
    // The first of a line is rank 1, the twelfth rank 12.
    CHECK(ace_goal(PlaneId::P12E) == 6);
    CHECK(tour_goal(PlaneId::P12E) == 5);
    CHECK(ace_goal(PlaneId::P26A) == 7);
    CHECK(tour_goal(PlaneId::P26A) == 6);
    const FighterLine us = fighter_line(Nation::US);
    CHECK(ace_goal(us.back()) == 5 + static_cast<int>(us.size()));
    CHECK(tour_goal(us.back()) == 4 + static_cast<int>(us.size()));
    // German planes earn Experte looks, the others Ace looks.
    CHECK(experte(PlaneId::Bf109B));
    CHECK_FALSE(experte(PlaneId::P26A));
    CHECK_FALSE(experte(PlaneId::Fury1));
}

TEST_CASE("Kills in one sortie unlock the Ace look once, and raise the best") {
    PlaneProgress p;
    CHECK(note_progress(p, PlaneId::P12E, 3, 0).empty());
    CHECK(p.best_kills == 3);
    CHECK_FALSE(owns_look(p, Look::Ace));
    // A new sortie starts again at 0; the best stays.
    CHECK(note_progress(p, PlaneId::P12E, 1, 0).empty());
    CHECK(p.best_kills == 3);
    const auto got = note_progress(p, PlaneId::P12E, 6, 0);
    REQUIRE(got.size() == 1u);
    CHECK(got[0] == Unlocked{PlaneId::P12E, Look::Ace});
    CHECK(owns_look(p, Look::Ace));
    CHECK_FALSE(owns_look(p, Look::Tour));
    CHECK(p.best_kills == 6);
    // Already unlocked: not again.
    CHECK(note_progress(p, PlaneId::P12E, 9, 0).empty());
    CHECK(p.best_kills == 9);
}

TEST_CASE("Clearing the wave unlocks the Tour Complete look; reaching it isn't enough") {
    PlaneProgress p;
    // Wave 5 under way: wave 4 is the highest cleared.
    CHECK(note_progress(p, PlaneId::P12E, 0, 4).empty());
    CHECK(p.best_wave == 4);
    const auto got = note_progress(p, PlaneId::P12E, 0, 5);
    REQUIRE(got.size() == 1u);
    CHECK(got[0].look == Look::Tour);
    CHECK(owns_look(p, Look::Tour));
}

TEST_CASE("Planes without looks never unlock any") {
    PlaneProgress p;
    CHECK(note_progress(p, PlaneId::F22A, 50, 50).empty());
    CHECK(note_progress(p, PlaneId::XWing, 50, 50).empty());
    CHECK(p.looks == 0);
}

TEST_CASE("The strip's words: ACE or EXPERTE ACHIEVED, TOUR COMPLETE (owner, 2026-12-09)") {
    const std::string ace = unlock_message(PlaneId::P40B, Look::Ace);
    CHECK(ace.rfind("ACE ACHIEVED - ", 0) == 0);
    CHECK(ace.size() >= std::string(" UNLOCKED").size());
    CHECK(ace.substr(ace.size() - 9) == " UNLOCKED");
    CHECK(unlock_message(PlaneId::Bf109E3, Look::Ace).rfind("EXPERTE ACHIEVED - ", 0) == 0);
    CHECK(unlock_message(PlaneId::Fury1, Look::Tour).rfind("TOUR COMPLETE - ", 0) == 0);
}

TEST_CASE("A locked look's goal and your best, for the later Achievements page") {
    PlaneProgress p;
    p.best_kills = 3;
    p.best_wave = 2;
    CHECK(goal_text(p, PlaneId::P12E, Look::Ace) == "6 KILLS IN ONE SORTIE - BEST 3");
    CHECK(goal_text(p, PlaneId::P12E, Look::Tour) == "CLEAR WAVE 5 - BEST 2");
    CHECK(goal_text(p, PlaneId::P12E, Look::Plain).empty());
}

TEST_CASE("A save keeps each plane's looks, the one worn and the bests (progress.txt format 3)") {
    Progress g;
    NationProgress& us = g.nations[static_cast<std::size_t>(nation_slot(Nation::US))];
    PlaneProgress& p12 = us.planes[0];
    p12.looks = static_cast<std::uint8_t>(1u << static_cast<unsigned>(Look::Tour));
    p12.look = Look::Tour;
    p12.best_kills = 4;
    p12.best_wave = 5;
    const std::string text = to_progress(g);
    CHECK(text.find("p12e.looks = tour\n") != std::string::npos);
    CHECK(text.find("p12e.look = tour\n") != std::string::npos);
    CHECK(text.find("p12e.best_kills = 4\n") != std::string::npos);
    CHECK(text.find("p12e.best_wave = 5\n") != std::string::npos);
    Progress back;
    std::string errors;
    CHECK(from_progress(text, back, errors));
    CHECK(errors.empty());
    CHECK(back == g);
    // A look worn has to be unlocked; a new save has only Plain.
    Progress fresh;
    CHECK(from_progress("format = 3\np12e.look = ace\n", fresh, errors));
    CHECK(fresh.nations[0].planes[0].look == Look::Plain);
    CHECK(Progress{}.nations[0].planes[0].looks == 0);
    // An older save (format 2) loads with only Plain.
    Progress old;
    CHECK(from_progress("format = 2\nus.points = 50\n", old, errors));
    CHECK(old.nations[0].planes[0].looks == 0);
    CHECK(old.nations[0].planes[0].look == Look::Plain);
}
