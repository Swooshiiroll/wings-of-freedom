#include <doctest/doctest.h>

#include <string>

#include "core/pad_icons.hpp"
#include "core/text.hpp"

using namespace wof;

TEST_CASE("Capitals: the game's text, all in capitals (#381)") {
    CHECK(capitals("Auto-Leveling") == "AUTO-LEVELING");
    CHECK(capitals("The nose levels when you let go") == "THE NOSE LEVELS WHEN YOU LET GO");
    CHECK(capitals("Enter: open   Esc: back") == "ENTER: OPEN   ESC: BACK");
    CHECK(capitals("ALREADY CAPITALS") == "ALREADY CAPITALS");
    CHECK(capitals("") == "");
}

TEST_CASE("Capitals: a typed name shows in capitals, the same length") {
    const std::string typed = "Battle of Britain (2)";
    CHECK(capitals(typed) == "BATTLE OF BRITAIN (2)");
    CHECK(capitals(typed).size() == typed.size()); // the fixed-width font: nothing moves
}

TEST_CASE("Capitals: digits, punctuation and pad button tokens are kept") {
    CHECK(capitals("v0.1.1-pre.30") == "V0.1.1-PRE.30");
    CHECK(capitals("1:2 half the enemies.") == "1:2 HALF THE ENEMIES.");
    std::string with_pad = "x: next";
    with_pad[0] = pad_token(PadButton::A); // a pad button's picture, a byte from 0x80
    const std::string shown = capitals(with_pad);
    CHECK(shown[0] == with_pad[0]);
    CHECK(is_pad_token(shown[0]));
    CHECK(shown.substr(1) == ": NEXT");
}

TEST_CASE("A paste takes the clipboard's first line with text on it, without its spaces (#456)") {
    CHECK(std::string(paste_line("203.0.113.7:47815")) == "203.0.113.7:47815");
    CHECK(std::string(paste_line("  203.0.113.7:47815 \r\n")) == "203.0.113.7:47815");
    CHECK(std::string(paste_line("\r\n\n  hawk\nand a second line")) == "hawk");
    CHECK(std::string(paste_line("Red Leader")) == "Red Leader"); // the spaces inside stay
    CHECK(paste_line("").empty());
    CHECK(paste_line(" \t\r\n \n").empty());
}
