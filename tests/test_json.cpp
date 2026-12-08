#include <doctest/doctest.h>

#include <ostream> // doctest prints std::string_view with it
#include <string>

#include "core/json.hpp"

using namespace wof;

namespace {

Json parsed(const char* text) {
    Json j;
    std::string error;
    REQUIRE_MESSAGE(parse_json(text, j, error), error);
    return j;
}

} // namespace

TEST_CASE("JSON: objects, arrays and every kind of value") {
    const Json j = parsed(R"( { "tag_name": "v0.1.0-pre.81", "draft": false, "prerelease": true,
        "size": 1874776, "ratio": -2.5e2, "body": null,
        "assets": [ {"name": "a"}, {"name": "b"} ], "empty": {}, "none": [] } )");
    CHECK(j.kind == Json::Kind::Object);
    CHECK(j.text("tag_name") == "v0.1.0-pre.81");
    CHECK_FALSE(j.flag("draft", true));
    CHECK(j.flag("prerelease"));
    CHECK(j.num("size") == 1874776.0);
    CHECK(j.num("ratio") == -250.0);
    REQUIRE(j.get("body") != nullptr);
    CHECK(j.get("body")->kind == Json::Kind::Null);
    CHECK(j.text("body", "none") == "none"); // null isn't a string
    const Json* assets = j.get("assets");
    REQUIRE(assets != nullptr);
    REQUIRE(assets->items.size() == 2);
    CHECK(assets->items[1].text("name") == "b");
    CHECK(j.get("empty")->members.empty());
    CHECK(j.get("none")->items.empty());
    CHECK(j.get("missing") == nullptr);
    CHECK(j.num("missing", 7.0) == 7.0);
}

TEST_CASE("JSON strings: escapes, \\u and surrogate pairs become UTF-8") {
    const Json j =
        parsed(R"(["a\"b\\c\/d\n\t", "\u00e9\u2013x", "\ud83d\ude80", "\ud83d", "caf\u00E9"])");
    CHECK(j.items[0].string == "a\"b\\c/d\n\t");
    CHECK(j.items[1].string == "\xc3\xa9\xe2\x80\x93x");
    CHECK(j.items[2].string == "\xf0\x9f\x9a\x80"); // a rocket
    CHECK(j.items[3].string == "\xef\xbf\xbd");     // a lone half: U+FFFD
    CHECK(j.items[4].string == "caf\xc3\xa9");
    CHECK(parsed("\"\xc3\xa9 as it is\"").string == "\xc3\xa9 as it is");
}

TEST_CASE("JSON that isn't, is refused with a line number and leaves nothing") {
    for (const char* bad :
         {"", "{", "[1,]", "{\"a\" 1}", "{\"a\":1,}", "[1 2]", "tru", "01", "1.", "-", "1e",
          "\"open", "\"a\nb\"", "\"\\x\"", "\"\\u12\"", "{} []", "1e400", "{a:1}"}) {
        CAPTURE(bad);
        Json j;
        j.kind = Json::Kind::Bool;
        std::string error;
        CHECK_FALSE(parse_json(bad, j, error));
        CHECK(j.kind == Json::Kind::Null);
        CHECK(error.starts_with("line "));
    }
    std::string error;
    Json j;
    CHECK_FALSE(parse_json("[\n1,\n2\n,]", j, error));
    CHECK(error.starts_with("line 4"));
}

TEST_CASE("JSON nested past the limit is refused, not a crash") {
    const std::string ok(static_cast<std::size_t>(kJsonMaxDepth), '[');
    std::string closed = ok + std::string(static_cast<std::size_t>(kJsonMaxDepth), ']');
    Json j;
    std::string error;
    CHECK(parse_json(closed, j, error));
    const std::string deep(100000, '[');
    CHECK_FALSE(parse_json(deep, j, error));
    CHECK(error.find("deep") != std::string::npos);
}
