#include <doctest/doctest.h>

#include "core/slots.hpp"

using namespace wof;

TEST_CASE("A slot file keeps its stamp and its progress") {
    Progress g;
    g.nations[0].points = 4500;
    g.nations[1].points = 1200;
    const std::string text = to_slot(g, {"0.1.0-pre.80", "2026-12-07 14:32"});
    CHECK(text.find("version = 0.1.0-pre.80\n") != std::string::npos);
    CHECK(text.find("saved = 2026-12-07 14:32\n") != std::string::npos);

    Progress back;
    SlotStamp stamp;
    std::string errors;
    CHECK(from_slot(text, back, stamp, errors));
    CHECK(errors.empty());
    CHECK(stamp.version == "0.1.0-pre.80");
    CHECK(stamp.saved == "2026-12-07 14:32");
    CHECK(back.nations[0].points == 4500);
    CHECK(back.nations[1].points == 1200);
}

TEST_CASE("A slot with no stamp reads, and its problems keep the file's line numbers") {
    Progress g;
    SlotStamp stamp;
    std::string errors;
    CHECK(from_slot("us.points = 300\n", g, stamp, errors));
    CHECK(stamp.version.empty());
    CHECK(g.nations[0].points == 300);

    CHECK_FALSE(from_slot("version = 0.1.0\nsaved = x\nnonsense = 1\n", g, stamp, errors));
    CHECK(errors.find("line 3") != std::string::npos);
    CHECK(stamp.version == "0.1.0"); // what was understood is kept
}

TEST_CASE("A slot saved before the real fits has its upgrades refunded as it's read (#267)") {
    const std::string old = "version = 0.1.0-pre.80\nsaved = 2026-12-06 20:00\n"
                            "us.points = 120\nus.flying = p36a\np12e.owned = 1\n"
                            "p36a.owned = 1\np36a.upgrades = sight\n";
    Prices prices;
    prices.sight = 450; // the prices given, not the defaults
    Progress g;
    SlotStamp stamp;
    std::string errors;
    CHECK(from_slot(old, g, stamp, errors, prices));
    CAPTURE(errors);
    CHECK(stamp.version == "0.1.0-pre.80");
    CHECK(g.nations[0].points == 120 + 450);
    CHECK(g.nations[0].refunded == 450);
    // Written back, it's a format 2 slot: no upgrades left to refund a second time.
    Progress again;
    CHECK(from_slot(to_slot(g, {"0.1.0", "2026-12-07 10:00"}), again, stamp, errors, prices));
    CHECK(again.nations[0].refunded == 0);
    CHECK(again.nations[0].points == 120 + 450);
}

TEST_CASE("Slot names: letters, digits, spaces and a little punctuation, 1 to 24 of them") {
    const std::vector<std::string> none;
    CHECK(check_slot_name("My campaign", none) == NameProblem::None);
    CHECK(check_slot_name("Hardcore UK (2)!", none) == NameProblem::None);
    CHECK(check_slot_name("o'Brien_1.5-a", none) == NameProblem::None);
    CHECK(check_slot_name("", none) == NameProblem::Empty);
    CHECK(check_slot_name(std::string(24, 'a'), none) == NameProblem::None);
    CHECK(check_slot_name(std::string(25, 'a'), none) == NameProblem::TooLong);
    for (const char* bad :
         {"a/b", "a\\b", "a:b", "a*b", "a?b", "a\"b", "a<b", "a>b", "a|b", "a\tb", "caf\xc3\xa9"}) {
        CAPTURE(bad);
        CHECK(check_slot_name(bad, none) == NameProblem::BadChar);
    }
    CHECK(check_slot_name(" lead", none) == NameProblem::Edges);
    CHECK(check_slot_name("trail ", none) == NameProblem::Edges);
    CHECK(check_slot_name(".hidden", none) == NameProblem::Edges);
    CHECK(check_slot_name("dots.", none) == NameProblem::Edges);
}

TEST_CASE("Windows' device names, and names taken in any case, are refused") {
    const std::vector<std::string> none;
    for (const char* bad : {"CON", "con", "Nul", "aux", "PRN", "COM1", "lpt9", "con.backup"}) {
        CAPTURE(bad);
        CHECK(check_slot_name(bad, none) == NameProblem::Reserved);
    }
    CHECK(check_slot_name("Console", none) == NameProblem::None);
    CHECK(check_slot_name("COM10", none) == NameProblem::None);
    const std::vector<std::string> taken{"My campaign"};
    CHECK(check_slot_name("my CAMPAIGN", taken) == NameProblem::Taken);
    CHECK(check_slot_name("My campaign 2", taken) == NameProblem::None);
    CHECK_FALSE(name_problem_text(NameProblem::Taken).empty());
    CHECK(name_problem_text(NameProblem::None).empty());
}

TEST_CASE("A new slot is called Campaign N, the first number free; a copy says so") {
    CHECK(next_slot_name({}) == "Campaign 1");
    CHECK(next_slot_name({"campaign 1", "Campaign 3"}) == "Campaign 2");
    CHECK(copy_slot_name("My campaign") == "My campaign (copy)");
    const std::string copy = copy_slot_name("Twenty four characters!");
    CHECK(copy.size() <= kSlotNameMax);
    CHECK(check_slot_name(copy, {}) == NameProblem::None);
    CHECK(copy_slot_name("Seventeen chars. a") == "Seventeen chars (copy)"); // no dot or space
}

TEST_CASE("Choosing a slot: the same version opens, an older one warns, a newer one is blocked") {
    CHECK(slot_open("0.1.0-pre.80", "0.1.0-pre.80") == SlotOpen::Open);
    CHECK(slot_open("0.1.0-pre.80", "0.1.0-pre.79") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.1", "0.1.0") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.0-pre.80", "0.1.0-pre.81") == SlotOpen::Block);
    CHECK(slot_open("0.1.0-pre.80", "0.1.0") == SlotOpen::Block);
    CHECK(slot_open("0.1.0-pre.80", "") == SlotOpen::WarnOlder); // no stamp: older
    CHECK(slot_open("0.1.0-pre.80", "made by hand") == SlotOpen::WarnOlder);
    CHECK(slot_open("v0.1.0-pre.80", "0.1.0-pre.80") == SlotOpen::Open); // a v is the same
}

TEST_CASE("A stable and its fixes open each other's saves, with a warning and a backup (#386)") {
    CHECK(slot_open("0.1.0", "0.1.0-1") == SlotOpen::WarnOlder); // a newer fix: never blocked
    CHECK(slot_open("0.1.0-1", "0.1.0") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.0-1", "0.1.0-2") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.0-2", "0.1.0-1") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.0-2", "0.1.0-2") == SlotOpen::Open);
    // Between versions, as ever: older warns, newer is blocked.
    CHECK(slot_open("0.1.1", "0.1.0-2") == SlotOpen::WarnOlder);
    CHECK(slot_open("0.1.0-2", "0.1.1") == SlotOpen::Block);
    CHECK(slot_open("0.1.0-2", "0.1.1-pre.3") == SlotOpen::Block);
    CHECK(slot_open("0.1.1-pre.3", "0.1.0-2") == SlotOpen::WarnOlder);
}

TEST_CASE("The slot list's version mark, and the warning's words") {
    CHECK(slot_version_mark("0.1.0", "0.1.0").empty());
    CHECK(slot_version_mark("0.1.1", "0.1.0") == " older");
    CHECK(slot_version_mark("0.1.0", "0.1.1") == " NEWER");
    CHECK(slot_version_mark("0.1.0-1", "0.1.0") == " older");
    CHECK(slot_version_mark("0.1.0", "0.1.0-1") == " newer"); // opened, with a warning
    CHECK(slot_version_mark("0.1.0-1", "0.1.0-2") == " newer");
    CHECK(slot_version_mark("0.1.0", "") == " older");

    CHECK(slot_warn_text("My campaign", "0.1.0-1", "0.1.0") ==
          "My campaign was saved by v0.1.0-1, another build of v0.1.0. A backup is kept before it "
          "opens.");
    CHECK(slot_warn_text("My campaign", "0.1.0", "0.1.0-2") ==
          "My campaign was saved by v0.1.0, another build of v0.1.0. A backup is kept before it "
          "opens.");
    CHECK(slot_warn_text("Old", "0.1.0-pre.80", "0.1.0") ==
          "Old was saved by v0.1.0-pre.80, an older version. It will be updated to v0.1.0; a "
          "backup of it is kept.");
    CHECK(slot_warn_text("Odd", "", "0.1.0") ==
          "Odd was saved by an unknown version. It will be updated to v0.1.0; a backup of it is "
          "kept.");
}

TEST_CASE("Builds that were never released are never blocked, nor do they block") {
    CHECK(slot_open("0.1.0-dev", "0.1.0-dev") == SlotOpen::Open);
    CHECK(slot_open("0.1.0-dev", "0.2.0") == SlotOpen::WarnOlder);        // a test build opens it
    CHECK(slot_open("0.1.0-pre.80", "0.1.0-dev") == SlotOpen::WarnOlder); // dev saves: never newer
    CHECK(slot_open("0.1.0-pre.80", "9.9.9-dev") == SlotOpen::WarnOlder);
}

TEST_CASE("The list puts the slot played last first, then by name") {
    std::vector<SlotInfo> slots{{"b", "", "2026-12-01 10:00", {}, true},
                                {"Never", "", "", {}, true},
                                {"a", "", "2026-12-05 09:00", {}, true},
                                {"apple", "", "", {}, true},
                                {"c", "", "2026-12-01 10:00", {}, true}};
    sort_slots(slots);
    CHECK(slots[0].name == "a");
    CHECK(slots[1].name == "b");
    CHECK(slots[2].name == "c");
    CHECK(slots[3].name == "apple");
    CHECK(slots[4].name == "Never");
}
