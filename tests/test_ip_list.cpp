#include "core/ip_list.hpp"

#include <array>
#include <string>
#include <vector>

#include "core/mp_files.hpp"

#include <doctest/doctest.h>

using namespace wof;

// The host's powers (design/multiplayer.md, The host's powers; #338 PR 7): the IP list, the ping
// limit, the name rule and the save handed to a new key.

namespace {

PublicKey key_of(std::uint8_t b) {
    PublicKey k{};
    k.fill(b);
    return k;
}

MpSave save_of(std::string pilot, std::uint8_t key, std::string ip) {
    MpSave s;
    s.pilot = std::move(pilot);
    s.key = key_of(key);
    s.ip = std::move(ip);
    return s;
}

} // namespace

TEST_CASE("An IP on the list is four numbers 0 to 255, exactly") {
    CHECK(ip_ok("192.168.0.115"));
    CHECK(ip_ok("0.0.0.0"));
    CHECK(ip_ok("255.255.255.255"));
    CHECK_FALSE(ip_ok(""));
    CHECK_FALSE(ip_ok("192.168.0"));
    CHECK_FALSE(ip_ok("192.168.0.1.5"));
    CHECK_FALSE(ip_ok("192.168.0.256"));
    CHECK_FALSE(ip_ok("192.168.00.1")); // no leading zeros: one IP, one way of writing it
    CHECK_FALSE(ip_ok("192.168..1"));
    CHECK_FALSE(ip_ok("192.168.0.1."));
    CHECK_FALSE(ip_ok("192.168.0.*")); // no ranges (owner)
    CHECK_FALSE(ip_ok("host.lan"));
    CHECK_FALSE(ip_ok("1234.1.1.1"));
}

TEST_CASE("The list takes each entry once, and only a real IP") {
    std::vector<IpEntry> list;
    CHECK(add_entry(list, {"10.0.0.2", "WREN", key_of(1)}));
    CHECK_FALSE(add_entry(list, {"10.0.0.2", "WREN", key_of(1)}));
    CHECK(add_entry(list, {"10.0.0.2", "", std::nullopt})); // that IP by itself is another entry
    CHECK_FALSE(add_entry(list, {"10.0.0", "", std::nullopt}));
    CHECK(list.size() == 2);
}

TEST_CASE("A ban keeps out its key or its IP, in either mode; a whitelist only its IPs") {
    IpList lists;
    lists.bans.push_back({"203.0.113.7", "BADGER", key_of(9)});
    lists.allowed.push_back({"10.0.0.5", "OSPREY", std::nullopt});
    // Blacklist: the banned key from anywhere, or anyone from the banned IP (owner: by either).
    CHECK(list_refuses(lists, false, key_of(9), "10.0.0.8", false) == RefuseReason::Banned);
    CHECK(list_refuses(lists, false, key_of(2), "203.0.113.7", false) == RefuseReason::Banned);
    CHECK_FALSE(list_refuses(lists, false, key_of(2), "10.0.0.8", false));
    // Whitelist: only the listed IPs; bans still hold.
    CHECK(list_refuses(lists, true, key_of(2), "10.0.0.8", false) == RefuseReason::NotListed);
    CHECK_FALSE(list_refuses(lists, true, key_of(2), "10.0.0.5", false));
    CHECK(list_refuses(lists, true, key_of(9), "10.0.0.5", false) == RefuseReason::Banned);
    // The host's own PC: always let in by the whitelist, and never kept out by an IP ban.
    CHECK_FALSE(list_refuses(lists, true, key_of(3), "127.0.0.1", true));
    IpList own_ip;
    own_ip.bans.push_back({"127.0.0.1", "", std::nullopt});
    CHECK_FALSE(list_refuses(own_ip, false, key_of(3), "127.0.0.1", true));
}

TEST_CASE("A host answers a status question from anyone but those its lists keep out (#388)") {
    IpList lists;
    lists.bans.push_back({"203.0.113.7", "BADGER", key_of(9)}); // BAN's: by key, and its IP
    lists.bans.push_back({"192.0.2.66", "", std::nullopt});     // an IP typed in
    lists.allowed.push_back({"10.0.0.5", "OSPREY", std::nullopt});
    // Blacklist: the internet too (owner), but not a banned IP, whichever way it was banned.
    CHECK(status_answered(lists, false, "198.51.100.20", false));
    CHECK(status_answered(lists, false, "192.168.1.30", false));
    CHECK_FALSE(status_answered(lists, false, "203.0.113.7", false));
    CHECK_FALSE(status_answered(lists, false, "192.0.2.66", false));
    // Whitelist: only the listed IPs; a ban still holds.
    CHECK(status_answered(lists, true, "10.0.0.5", false));
    CHECK_FALSE(status_answered(lists, true, "198.51.100.20", false));
    CHECK_FALSE(status_answered(lists, true, "192.168.1.30", false)); // a LAN's too
    lists.allowed.push_back({"192.0.2.66", "", std::nullopt});
    CHECK_FALSE(status_answered(lists, true, "192.0.2.66", false));
    // The host's own PC: always.
    CHECK(status_answered(lists, true, "127.0.0.1", true));
    IpList own_ip;
    own_ip.bans.push_back({"127.0.0.1", "", std::nullopt});
    CHECK(status_answered(own_ip, false, "127.0.0.1", true));
    CHECK(status_answered(IpList{}, false, "8.8.8.8", false)); // no lists: everyone
}

TEST_CASE("The ping limit steps OFF, 50 to 300 ms, and stays at the ends") {
    CHECK(ping_step(0, 1) == 50);
    CHECK(ping_step(50, 1) == 75);
    CHECK(ping_step(250, 1) == 300);
    CHECK(ping_step(300, 1) == 300);
    CHECK(ping_step(300, -1) == 250);
    CHECK(ping_step(50, -1) == 0);
    CHECK(ping_step(0, -1) == 0);
    CHECK(ping_step(120, 1) == 150); // between steps: the nearest that way
    CHECK(ping_step(120, -1) == 100);
}

TEST_CASE("A joiner's ping is the middle of their pings: one slow packet refuses nobody") {
    const std::array<int, 3> one_slow{40, 900, 45};
    CHECK(judged_ping(one_slow) == 45);
    const std::array<int, 3> slow{180, 210, 190};
    CHECK(judged_ping(slow) == 190);
    CHECK(judged_ping(std::span<const int>{}) == -1);
    // Judged less a frame (owner, 2026-12-13): 65 measured is under a 50 limit; 70 is over.
    const std::array<int, 3> close{64, 65, 66};
    CHECK_FALSE(ping_over(close, 50));
    const std::array<int, 3> over{69, 70, 71};
    CHECK(ping_over(over, 50));
    CHECK_FALSE(ping_over(over, 0)); // no limit
}

TEST_CASE("multiplayer.txt keeps the IP list, its mode and the ping limit") {
    MpIdentity id;
    id.name = "KESTREL";
    id.seed.fill(7);
    id.host.whitelist = true;
    id.host.ping_limit_ms = 150;
    id.lists.bans.push_back({"203.0.113.7", "BADGER", key_of(9)});
    id.lists.bans.push_back({"198.51.100.20", "", std::nullopt});
    id.lists.bans.push_back({"192.0.2.8", "RED BARON", key_of(3)}); // a name with spaces in it
    id.lists.allowed.push_back({"10.0.0.5", "OSPREY", std::nullopt});
    id.lists.allowed.push_back({"10.0.0.6", "", std::nullopt});
    id.lists.allowed.push_back({"10.0.0.7", "THE RED BARON", std::nullopt});
    MpIdentity back;
    std::string errors;
    REQUIRE(from_identity(to_identity(id), back, errors));
    CHECK(errors.empty());
    CHECK(back.host.whitelist);
    CHECK(back.host.ping_limit_ms == 150);
    CHECK(back.lists == id.lists);
    // A bad line is reported and skipped; the rest is kept.
    MpIdentity odd;
    std::string bad;
    REQUIRE(from_identity(to_identity(id) +
                              "ban = 1.2.3 -\nallow = 10.0.0.300 WREN\nhost.ping_limit = 120\n",
                          odd, bad));
    CHECK(bad.find("ban") != std::string::npos);
    CHECK(bad.find("allow") != std::string::npos);
    CHECK(bad.find("ping_limit") != std::string::npos);
    CHECK(odd.lists == id.lists);
    CHECK(odd.host.ping_limit_ms == 150);
}

TEST_CASE("A name belongs to the save that has it: anyone else by that name is refused") {
    const std::vector<MpSave> saves{save_of("WREN", 1, "10.0.0.2"),
                                    save_of("OSPREY", 2, "10.0.0.3")};
    CHECK_FALSE(name_refused(saves, "WREN", key_of(1), "10.0.0.99")); // their key
    CHECK_FALSE(name_refused(saves, "wren", key_of(7), "10.0.0.2"));  // a lost key, same IP
    CHECK(name_refused(saves, "WREN", key_of(7), "10.0.0.99"));       // someone else
    CHECK(name_refused(saves, "Wren", key_of(2), "10.0.0.3")); // OSPREY's key can't take WREN's
    CHECK_FALSE(name_refused(saves, "BADGER", key_of(7), "10.0.0.99")); // a free name
    CHECK_FALSE(name_refused(saves, "BADGER", key_of(2), "10.0.0.3"));  // OSPREY, renamed
}

TEST_CASE("SAVE hands a lost key's save to the new key and name, and the new save goes") {
    std::vector<MpSave> saves{save_of("WREN", 1, "10.0.0.2"), save_of("OSPREY", 2, "10.0.0.3"),
                              save_of("WREN2", 3, "203.0.113.9")};
    saves[0].progress.nations[0].points = 4200;
    const int at = hand_save(saves, 0, 2);
    REQUIRE(at == 0);
    REQUIRE(saves.size() == 2);
    CHECK(saves[0].key == key_of(3));
    CHECK(saves[0].pilot == "WREN2");
    CHECK(saves[0].ip == "203.0.113.9");
    CHECK(saves[0].progress.nations[0].points == 4200);
    CHECK(saves[1].pilot == "OSPREY");
    // The moved save past the removed one moves down one.
    std::vector<MpSave> later{save_of("WREN2", 3, "203.0.113.9"), save_of("WREN", 1, "10.0.0.2")};
    CHECK(hand_save(later, 1, 0) == 0);
    CHECK(later.size() == 1);
    CHECK(later[0].key == key_of(3));
    CHECK(hand_save(later, 0, 0) == -1);
    CHECK(hand_save(later, 0, 5) == -1);
}
