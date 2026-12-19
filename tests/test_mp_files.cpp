#include "core/mp_files.hpp"

#include <string>
#include <vector>

#include <doctest/doctest.h>

using namespace wof;

// Multiplayer's files (design/multiplayer.md, Players, names and saves; #338).

TEST_CASE("multiplayer.txt keeps your name and secret seed, and refuses a bad one") {
    MpIdentity id;
    id.name = "Kestrel";
    for (std::size_t i = 0; i < id.seed.size(); ++i) {
        id.seed[i] = static_cast<std::uint8_t>(i * 7);
    }
    MpIdentity back;
    std::string errors;
    REQUIRE(from_identity(to_identity(id), back, errors));
    CHECK(errors.empty());
    CHECK(back.name == id.name);
    CHECK(back.seed == id.seed);

    std::string bad;
    CHECK_FALSE(from_identity("name = Kestrel\nseed = 1234\n", back, bad));
    CHECK(bad.find("line 2") != std::string::npos);
    std::string no_name;
    CHECK_FALSE(from_identity("seed = " + std::string(64, 'a') + "\n", back, no_name));
}

TEST_CASE("multiplayer.txt remembers Host setup, the password too, and the last address") {
    MpIdentity id;
    id.name = "Kestrel";
    id.seed.fill(9);
    id.host.max_players = 3;
    id.host.rules.waves = WaveScaling::Double; // not kept here: each co-op save keeps its own
    id.host.password = "h#wk=1";               // a # would start a comment, an = would end the key
    id.host.port = 47900;
    id.address = "192.168.0.50:47900";
    MpIdentity back;
    std::string errors;
    REQUIRE(from_identity(to_identity(id), back, errors));
    CHECK(errors.empty());
    CHECK(back.host.max_players == 3);
    CHECK(back.host.rules == GameRules{}); // (design/coop_saves.md)
    CHECK(to_identity(id).find("rules.") == std::string::npos);
    CHECK(back.host.password == "h#wk=1");
    CHECK(back.host.port == 47900);
    CHECK(back.address == "192.168.0.50:47900");
    // No password: an empty line, read back as none.
    id.host.password.clear();
    REQUIRE(from_identity(to_identity(id), back, errors));
    CHECK(back.host.password.empty());
    CHECK(errors.empty());
    // The first file (just a name and a seed): the defaults.
    const std::string first = "name = Kestrel\nseed = " + std::string(64, 'a') + "\n";
    REQUIRE(from_identity(first, back, errors));
    CHECK(back.host.max_players == LobbySettings{}.max_players);
    CHECK(back.host.port == 47815);
    CHECK(back.address.empty());
    // Bad lines are reported and left at their defaults; the name and key still count.
    std::string bad;
    REQUIRE(from_identity(first + "host.players = 12\nhost.enemy = mars\nhost.port = 0\n"
                                  "host.password = zz\naddress = a b\n",
                          back, bad));
    CHECK(back.host.max_players == LobbySettings{}.max_players);
    CHECK(back.host.rules == GameRules{});
    CHECK(back.host.port == 47815);
    CHECK(back.host.password.empty());
    CHECK(back.address.empty());
    for (const char* line : {"line 3", "line 4", "line 5", "line 6", "line 7"}) {
        CHECK(bad.find(line) != std::string::npos);
    }
}

TEST_CASE("servers.txt keeps Join's saved servers in their order, beside multiplayer.txt (#388)") {
    const std::vector<SavedServer> servers = {{"THURSDAY CREW", "203.0.113.7"},
                                              {"HARRIER'S (OLD)", "harrier.example.net:47900"},
                                              {"A", "10.0.0.1"}};
    std::string errors;
    CHECK(from_servers(to_servers(servers), errors) == servers);
    CHECK(errors.empty());
    CHECK(to_servers(servers).find("server = 203.0.113.7 THURSDAY CREW\n") != std::string::npos);
    CHECK(from_servers(to_servers({}), errors).empty());
    CHECK(from_servers("", errors).empty()); // no file yet
    // multiplayer.txt has none of them (owner: their own file, which older builds never touch).
    MpIdentity id;
    id.name = "Kestrel";
    id.seed.fill(4);
    CHECK(to_identity(id).find("server") == std::string::npos);
    // A bad line is reported and skipped, the rest kept in order; past 50, the rest are dropped.
    std::string bad;
    const std::vector<SavedServer> back =
        from_servers("server = 10.0.0.1 ONE\n"
                     "server = 10.0.0.2\n"          // no name
                     "server = :47815 BAD\n"        // no host
                     "server = 10.0.0.3 BAD#NAME\n" // (a comment cuts it: BAD)
                     "server = 10.0.0.4 T~O\n"      // a letter a name can't hold
                     "server = 10.0.0.6:0 ZERO\n"   // no port 0
                     "server = 10.0.0.7: NONE\n"    // a colon with no port
                     "name = Kestrel\n"             // not this file's
                     "server = 10.0.0.5 TWO\n",
                     bad);
    REQUIRE(back.size() == 3);
    CHECK(back[0] == SavedServer{"ONE", "10.0.0.1"});
    CHECK(back[1] == SavedServer{"BAD", "10.0.0.3"});
    CHECK(back[2] == SavedServer{"TWO", "10.0.0.5"});
    for (const char* line : {"line 2", "line 3", "line 5", "line 6", "line 7", "line 8"}) {
        CHECK(bad.find(line) != std::string::npos);
    }
    std::string many;
    for (std::size_t i = 0; i < kMaxServers + 2; ++i) {
        many += "server = 10.0.1." + std::to_string(i) + " BOX " + std::to_string(i) + "\n";
    }
    std::string over;
    const std::vector<SavedServer> capped = from_servers(many, over);
    CHECK(capped.size() == kMaxServers);
    CHECK(capped.back().name == "BOX 49");
    CHECK(over.find("more than 50 saved servers") != std::string::npos);
}

TEST_CASE("A host's save of a player keeps whose it is and their progress") {
    MpSave s;
    s.pilot = "Osprey";
    s.key[0] = 0xab;
    s.key[31] = 0x01;
    s.ip = "192.168.1.30";
    s.progress.nations[0].points = 1450;
    s.stamp.version = "0.1.1";
    s.stamp.saved = "2026-12-12 21:00";
    MpSave back;
    std::string errors;
    REQUIRE(from_mp_save(to_mp_save(s), back, errors));
    CHECK(errors.empty());
    CHECK(back.pilot == "Osprey");
    CHECK(back.key == s.key);
    CHECK(back.ip == "192.168.1.30");
    CHECK(back.progress.nations[0].points == 1450);
    CHECK(back.stamp.version == "0.1.1");
    CHECK(mp_save_file(s.key) == "ab00000000000000.txt");
}

TEST_CASE("A joining player's save: by key, else by name and IP for a lost key, else new") {
    std::vector<MpSave> saves(2);
    saves[0].pilot = "Osprey";
    saves[0].key[0] = 1;
    saves[0].ip = "192.168.1.30";
    saves[1].pilot = "Wren";
    saves[1].key[0] = 2;
    saves[1].ip = "192.168.1.31";
    PublicKey mine{};
    mine[0] = 2;
    CHECK(match_save(saves, "Wren", mine, "10.0.0.9").index == 1); // the key, from anywhere
    CHECK_FALSE(match_save(saves, "Wren", mine, "10.0.0.9").rekey);
    PublicKey lost{};
    lost[0] = 9;
    const SaveMatch found = match_save(saves, "osprey", lost, "192.168.1.30");
    CHECK(found.index == 0); // a new key: the same name (any case) from the same IP
    CHECK(found.rekey);
    CHECK(match_save(saves, "Osprey", lost, "192.168.1.99").index == -1); // another IP: new
    CHECK(match_save(saves, "Kestrel", lost, "192.168.1.30").index == -1);
}

TEST_CASE("An older multiplayer.txt's game rows read as their nearest game rules (#361)") {
    const std::string old = "name = Kestrel\nseed = " + std::string(64, 'a') +
                            "\nhost.enemy = united kingdom\nhost.friendly_fire = off\n"
                            "host.teamkill_penalty = on\nhost.enemy_aim = strict\n"
                            "host.enemy_collisions = off\n";
    MpIdentity back;
    std::string errors;
    REQUIRE(from_identity(old, back, errors));
    CHECK(errors.empty());
    CHECK(back.host.rules.enemy_nations == kEnemyUK);
    CHECK(back.host.rules.friendly_fire == FriendlyFire::None);
    CHECK(back.host.rules.penalty == Penalty::OneOne);
    CHECK(back.host.rules.enemy_aim == EnemyAim::Tight);
    CHECK(back.host.rules.collisions == Collisions::EnemiesOnly);
    // Written again, neither: the rules are each co-op save's own now (design/coop_saves.md).
    const std::string now = to_identity(back);
    CHECK(now.find("rules.") == std::string::npos);
    CHECK(now.find("host.enemy_aim") == std::string::npos);
}
