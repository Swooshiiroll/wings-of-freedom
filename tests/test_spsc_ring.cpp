#include "core/spsc_ring.hpp"

#include <cstdint>
#include <thread>

#include <doctest/doctest.h>

using namespace wof;

TEST_CASE("The ring hands items over in order, holds N, and refuses one more until one's taken") {
    SpscRing<int, 4> ring;
    CHECK(ring.empty());
    CHECK(SpscRing<int, 4>::capacity() == 4);
    int out = -1;
    CHECK_FALSE(ring.pop(out));
    CHECK(out == -1);
    for (int i = 1; i <= 4; ++i) {
        CHECK(ring.push(i));
    }
    CHECK(ring.size() == 4);
    CHECK_FALSE(ring.push(5)); // full: nothing changes
    CHECK(ring.size() == 4);
    CHECK(ring.pop(out));
    CHECK(out == 1);
    CHECK(ring.push(5));
    for (int want = 2; want <= 5; ++want) {
        CHECK(ring.pop(out));
        CHECK(out == want);
    }
    CHECK(ring.empty());
    // Round and round many times past its end.
    for (int i = 0; i < 1000; ++i) {
        CHECK(ring.push(i));
        CHECK(ring.push(i + 1));
        CHECK(ring.pop(out));
        CHECK(out == i);
        CHECK(ring.pop(out));
        CHECK(out == i + 1);
    }
}

TEST_CASE("Between two threads nothing is lost, doubled or reordered") {
    struct Item {
        std::uint32_t n = 0;
        std::uint32_t check = 0; // n's complement: a torn copy would show
    };
    constexpr std::uint32_t kCount = 200'000;
    SpscRing<Item, 64> ring;
    std::thread producer([&ring] {
        for (std::uint32_t n = 0; n < kCount;) {
            if (ring.push(Item{n, ~n})) {
                ++n;
            } else {
                std::this_thread::yield();
            }
        }
    });
    std::uint32_t next = 0;
    bool in_order = true;
    while (next < kCount) {
        Item it;
        if (ring.pop(it)) {
            in_order = in_order && it.n == next && it.check == ~next;
            ++next;
        } else {
            std::this_thread::yield();
        }
    }
    producer.join();
    CHECK(in_order);
    CHECK(next == kCount);
    CHECK(ring.empty());
}
