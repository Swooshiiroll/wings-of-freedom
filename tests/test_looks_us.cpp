#include "core/look.hpp"

#include <doctest/doctest.h>

#include "core/fighter.hpp"
#include "core/planes.hpp"

// The US line's looks, one by one (#290): what test_looks.cpp's shared checks don't cover (each
// look's colours, marks and spinner, as the owner approved them).

using namespace wof;

TEST_CASE("US looks: placeholder until the looks are built") {
    CHECK(kLookCount == 3);
}
