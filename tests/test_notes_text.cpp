#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "core/notes_text.hpp"

using namespace wof;

using Lines = std::vector<std::string>;

TEST_CASE("Characters the font lacks become plain ones") {
    CHECK(plain_ascii("a \xe2\x80\x93 b \xe2\x80\x94 c") == "a - b - c"); // en, em dash
    CHECK(plain_ascii("\xe2\x80\x9chi\xe2\x80\x9d \xe2\x80\x98x\xe2\x80\x99") == "\"hi\" 'x'");
    CHECK(plain_ascii("wait\xe2\x80\xa6") == "wait...");
    CHECK(plain_ascii("J\xc3\xa4ger Fran\xc3\xa7ois \xc3\x89lan") == "Jager Francois Elan");
    CHECK(plain_ascii("Stra\xc3\x9f"
                      "e") == "Strasse");
    CHECK(plain_ascii("2\xc3\x97"
                      "3, 30\xc2\xb0") == "2x3, 30 deg");
    CHECK(plain_ascii("a\tb") == "a b");
    CHECK(plain_ascii("one\r\ntwo\x01\x7f") == "one\r\ntwo"); // line breaks stay
    CHECK(plain_ascii("\xf0\x9f\x9a\x80 go") == "? go");      // no plain one
    CHECK(plain_ascii("bad \xff byte") == "bad ? byte");
    CHECK(plain_ascii("cut \xe2\x80") == "cut ??"); // a character cut short
}

TEST_CASE("Markdown marks go: headings in capitals, bold, code and link addresses dropped") {
    const Lines lines = notes_lines("## [Unreleased]\n\n### Fly and fight (v0.1)\n\n"
                                    "The **first** build: `tuning.txt` and "
                                    "[the doc](https://example.test/x) and ![a pic](p.png).\n",
                                    80);
    CHECK(lines == Lines{"[UNRELEASED]", "", "FLY AND FIGHT (V0.1)", "",
                         "The first build: tuning.txt and the doc and a pic."});
}

TEST_CASE("Lists hang under their text; continued lines join their item; one blank between") {
    const Lines lines = notes_lines("- **Points** from kills and destroyed flak\n"
                                    "  are banked each time you land.\n"
                                    "  - nested one\n"
                                    "* star item\n\n\n\nA paragraph\nthat goes on.\n---\nEnd",
                                    24);
    CHECK(lines == Lines{"- Points from kills and", "  destroyed flak are",
                         "  banked each time you", "  land.", "  - nested one", "- star item", "",
                         "A paragraph that goes", "on.", "", "End"});
}

TEST_CASE("Wrapping keeps to the width, cutting a word longer than a line") {
    const Lines lines = notes_lines("abcdefghijklmnopqrstuvwxyz and more", 10);
    CHECK(lines == Lines{"abcdefghij", "klmnopqrst", "uvwxyz and", "more"});
    for (const std::string& l : notes_lines("- a list item that wraps at a narrow width", 12)) {
        CHECK(l.size() <= 12);
    }
    CHECK(notes_lines("", 30).empty());
    CHECK(notes_lines("\r\n\r\n# Title\r\n", 30) == Lines{"TITLE"});
}

TEST_CASE("The panel shows a release's change log, or the whole of notes without one") {
    CHECK(notes_lines(change_log("## Change log\n\n- Fly with a pad\n\n## Release notes\n\n- Long"),
                      40) == Lines{"- Fly with a pad"});
    CHECK(change_log("## [Unreleased]\n\n- Old notes") == "## [Unreleased]\n\n- Old notes");
}
