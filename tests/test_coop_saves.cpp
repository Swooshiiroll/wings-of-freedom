#include "core/coop_saves.hpp"

#include <string>
#include <vector>

#include "core/slot_list.hpp"

#include <doctest/doctest.h>

using namespace wof;

// Co-op saves (design/coop_saves.md, #361): save.txt, and the list's co-op names.

TEST_CASE("A new co-op save is on the default rules, unlocked, its vault and best wave empty") {
    const CoopSave s;
    CHECK(s.stamp.has_rules);
    CHECK(s.stamp.rules == GameRules{});
    CHECK_FALSE(s.stamp.rules_locked);
    CHECK(s.vault == 0);
    CHECK(s.best_wave == 0);
}

TEST_CASE("save.txt keeps the rules, the lock, the vault and the best wave") {
    CoopSave s;
    s.stamp.version = "0.1.1";
    s.stamp.saved = "2026-12-15 20:10";
    s.stamp.rules.waves = WaveScaling::Double;
    s.stamp.rules.banks = BanksRule::Shared;
    s.stamp.rules_locked = true;
    s.vault = 4321;
    s.best_wave = 12;
    const std::string text = to_coop_save(s);
    CHECK(text.find("rules.locked = yes\n") != std::string::npos);
    CHECK(text.find("vault = 4321\n") != std::string::npos);
    CHECK(text.find("best_wave = 12\n") != std::string::npos);
    CoopSave back;
    std::string errors;
    CHECK(from_coop_save(text, back, errors));
    CHECK(errors.empty());
    CHECK(back.stamp.version == "0.1.1");
    CHECK(back.stamp.saved == "2026-12-15 20:10");
    CHECK(back.stamp.rules == s.stamp.rules);
    CHECK(back.stamp.rules_locked);
    CHECK(back.vault == 4321);
    CHECK(back.best_wave == 12);
}

TEST_CASE("A line save.txt doesn't understand is reported; the rest is read") {
    CoopSave s;
    std::string errors;
    CHECK_FALSE(
        from_coop_save("vault = lots\nbest_wave = 3\nfuel = 9\nrules.locked = maybe\n", s, errors));
    CHECK(errors.find("line 1") != std::string::npos);
    CHECK(errors.find("line 3") != std::string::npos);
    CHECK(errors.find("line 4") != std::string::npos);
    CHECK(s.best_wave == 3);
    CHECK(s.vault == 0);
    CHECK(s.stamp.rules_locked); // a lock not understood fails closed, as a slot's
    CoopSave neg;
    CHECK_FALSE(from_coop_save("vault = -5\n", neg, errors));
    CHECK(neg.vault == 0);
}

TEST_CASE("A save.txt with no lock line has its rules fixed; a new save's reads back open") {
    CoopSave cut;
    std::string errors;
    CHECK(from_coop_save("version = 0.1.1\nbest_wave = 4\n", cut, errors));
    CHECK(cut.stamp.rules_locked); // fails closed, as a slot's
    CoopSave fresh;
    CHECK(from_coop_save(to_coop_save(CoopSave{}), fresh, errors));
    CHECK(errors.empty());
    CHECK_FALSE(fresh.stamp.rules_locked);
}

TEST_CASE("The co-op list suggests Co-op 1, Co-op 2 for a new save (owner)") {
    CHECK(next_slot_name({}, "Co-op") == "Co-op 1");
    CHECK(next_slot_name({"co-op 1", "Co-op 3"}, "Co-op") == "Co-op 2");
    CHECK(next_slot_name({}) == "Campaign 1"); // a slot's, as before
    SlotList l = open_slot_list({}, "0.1.1");
    l.new_base = "Co-op";
    slot_begin_new(l);
    REQUIRE(l.mode == SlotMode::Naming);
    CHECK(l.text == "Co-op 1");
}
