#include "core/json.hpp"

#include <charconv>
#include <cmath>
#include <system_error>

namespace wof {
namespace {

class Reader {
  public:
    explicit Reader(std::string_view text) : s_(text) {}

    bool document(Json& out) {
        space();
        if (!value(out, 0)) {
            return false;
        }
        space();
        return at_ == s_.size() || fail("text after the end");
    }

    [[nodiscard]] const std::string& error() const noexcept { return error_; }

  private:
    std::string_view s_;
    std::size_t at_ = 0;
    std::string error_;

    bool fail(const char* what) {
        if (error_.empty()) {
            int line = 1;
            for (std::size_t i = 0; i < at_ && i < s_.size(); ++i) {
                line += s_[i] == '\n' ? 1 : 0;
            }
            error_ = "line " + std::to_string(line) + ": " + what;
        }
        return false;
    }

    void space() noexcept {
        while (at_ < s_.size() &&
               (s_[at_] == ' ' || s_[at_] == '\t' || s_[at_] == '\n' || s_[at_] == '\r')) {
            ++at_;
        }
    }

    bool word(std::string_view w) {
        if (s_.substr(at_, w.size()) != w) {
            return fail("unexpected word");
        }
        at_ += w.size();
        return true;
    }

    bool value(Json& out, int depth) {
        if (at_ >= s_.size()) {
            return fail("unexpected end");
        }
        switch (s_[at_]) {
        case '{':
            return object(out, depth + 1);
        case '[':
            return array(out, depth + 1);
        case '"':
            out.kind = Json::Kind::String;
            return string(out.string);
        case 't':
            out.kind = Json::Kind::Bool;
            out.boolean = true;
            return word("true");
        case 'f':
            out.kind = Json::Kind::Bool;
            out.boolean = false;
            return word("false");
        case 'n':
            out.kind = Json::Kind::Null;
            return word("null");
        default:
            return number(out);
        }
    }

    bool object(Json& out, int depth) {
        if (depth > kJsonMaxDepth) {
            return fail("nested too deep");
        }
        out.kind = Json::Kind::Object;
        ++at_; // {
        space();
        if (at_ < s_.size() && s_[at_] == '}') {
            ++at_;
            return true;
        }
        for (;;) {
            space();
            if (at_ >= s_.size() || s_[at_] != '"') {
                return fail("expected a key");
            }
            std::string key;
            if (!string(key)) {
                return false;
            }
            space();
            if (at_ >= s_.size() || s_[at_] != ':') {
                return fail("expected ':'");
            }
            ++at_;
            space();
            Json member;
            if (!value(member, depth)) {
                return false;
            }
            out.members.emplace_back(std::move(key), std::move(member));
            space();
            if (at_ < s_.size() && s_[at_] == ',') {
                ++at_;
                continue;
            }
            if (at_ < s_.size() && s_[at_] == '}') {
                ++at_;
                return true;
            }
            return fail("expected ',' or '}'");
        }
    }

    bool array(Json& out, int depth) {
        if (depth > kJsonMaxDepth) {
            return fail("nested too deep");
        }
        out.kind = Json::Kind::Array;
        ++at_; // [
        space();
        if (at_ < s_.size() && s_[at_] == ']') {
            ++at_;
            return true;
        }
        for (;;) {
            space();
            Json item;
            if (!value(item, depth)) {
                return false;
            }
            out.items.push_back(std::move(item));
            space();
            if (at_ < s_.size() && s_[at_] == ',') {
                ++at_;
                continue;
            }
            if (at_ < s_.size() && s_[at_] == ']') {
                ++at_;
                return true;
            }
            return fail("expected ',' or ']'");
        }
    }

    // Four hex digits after \u.
    bool hex4(unsigned& out) {
        if (at_ + 4 > s_.size()) {
            return fail("short \\u escape");
        }
        out = 0;
        for (int i = 0; i < 4; ++i) {
            const char c = s_[at_++];
            out <<= 4u;
            if (c >= '0' && c <= '9') {
                out |= static_cast<unsigned>(c - '0');
            } else if (c >= 'a' && c <= 'f') {
                out |= static_cast<unsigned>(c - 'a' + 10);
            } else if (c >= 'A' && c <= 'F') {
                out |= static_cast<unsigned>(c - 'A' + 10);
            } else {
                return fail("bad \\u escape");
            }
        }
        return true;
    }

    static void utf8(std::string& out, unsigned cp) {
        if (cp < 0x80u) {
            out.push_back(static_cast<char>(cp));
        } else if (cp < 0x800u) {
            out.push_back(static_cast<char>(0xC0u | (cp >> 6u)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else if (cp < 0x10000u) {
            out.push_back(static_cast<char>(0xE0u | (cp >> 12u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        } else {
            out.push_back(static_cast<char>(0xF0u | (cp >> 18u)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 12u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | ((cp >> 6u) & 0x3Fu)));
            out.push_back(static_cast<char>(0x80u | (cp & 0x3Fu)));
        }
    }

    bool string(std::string& out) {
        ++at_; // the opening quote
        for (;;) {
            if (at_ >= s_.size()) {
                return fail("unended string");
            }
            const char c = s_[at_++];
            if (c == '"') {
                return true;
            }
            if (static_cast<unsigned char>(c) < 0x20u) {
                return fail("control character in a string");
            }
            if (c != '\\') {
                out.push_back(c); // UTF-8 passes through as it is
                continue;
            }
            if (at_ >= s_.size()) {
                return fail("unended string");
            }
            const char e = s_[at_++];
            switch (e) {
            case '"':
            case '\\':
            case '/':
                out.push_back(e);
                break;
            case 'b':
                out.push_back('\b');
                break;
            case 'f':
                out.push_back('\f');
                break;
            case 'n':
                out.push_back('\n');
                break;
            case 'r':
                out.push_back('\r');
                break;
            case 't':
                out.push_back('\t');
                break;
            case 'u': {
                unsigned cp = 0;
                if (!hex4(cp)) {
                    return false;
                }
                // A surrogate pair makes one character; a lone half becomes U+FFFD.
                if (cp >= 0xD800u && cp <= 0xDBFFu && s_.substr(at_, 2) == "\\u") {
                    at_ += 2;
                    unsigned low = 0;
                    if (!hex4(low)) {
                        return false;
                    }
                    cp = low >= 0xDC00u && low <= 0xDFFFu
                             ? 0x10000u + ((cp - 0xD800u) << 10u) + (low - 0xDC00u)
                             : 0xFFFDu;
                } else if (cp >= 0xD800u && cp <= 0xDFFFu) {
                    cp = 0xFFFDu;
                }
                utf8(out, cp);
                break;
            }
            default:
                return fail("bad escape");
            }
        }
    }

    bool number(Json& out) {
        // The JSON grammar: -?(0|[1-9][0-9]*)(\.[0-9]+)?([eE][+-]?[0-9]+)?
        const std::size_t start = at_;
        const auto digits = [&]() {
            const std::size_t from = at_;
            while (at_ < s_.size() && s_[at_] >= '0' && s_[at_] <= '9') {
                ++at_;
            }
            return at_ > from;
        };
        if (at_ < s_.size() && s_[at_] == '-') {
            ++at_;
        }
        if (at_ < s_.size() && s_[at_] == '0') {
            ++at_;
        } else if (!digits()) {
            at_ = start;
            return fail("unexpected character");
        }
        if (at_ < s_.size() && s_[at_] == '.') {
            ++at_;
            if (!digits()) {
                return fail("bad number");
            }
        }
        if (at_ < s_.size() && (s_[at_] == 'e' || s_[at_] == 'E')) {
            ++at_;
            if (at_ < s_.size() && (s_[at_] == '+' || s_[at_] == '-')) {
                ++at_;
            }
            if (!digits()) {
                return fail("bad number");
            }
        }
        double v = 0.0;
        const char* first = s_.data() + start;
        const char* last = s_.data() + at_;
        const auto [end, ec] = std::from_chars(first, last, v);
        if (ec != std::errc{} || end != last || !std::isfinite(v)) {
            return fail("number out of range");
        }
        out.kind = Json::Kind::Number;
        out.number = v;
        return true;
    }
};

} // namespace

const Json* Json::get(std::string_view key) const noexcept {
    if (kind != Kind::Object) {
        return nullptr;
    }
    for (const auto& [k, v] : members) {
        if (k == key) {
            return &v;
        }
    }
    return nullptr;
}

std::string_view Json::text(std::string_view key, std::string_view fallback) const noexcept {
    const Json* v = get(key);
    return v != nullptr && v->kind == Kind::String ? std::string_view(v->string) : fallback;
}

double Json::num(std::string_view key, double fallback) const noexcept {
    const Json* v = get(key);
    return v != nullptr && v->kind == Kind::Number ? v->number : fallback;
}

bool Json::flag(std::string_view key, bool fallback) const noexcept {
    const Json* v = get(key);
    return v != nullptr && v->kind == Kind::Bool ? v->boolean : fallback;
}

bool parse_json(std::string_view text, Json& out, std::string& error) {
    Reader r(text);
    Json doc;
    if (!r.document(doc)) {
        error = r.error();
        out = Json{};
        return false;
    }
    out = std::move(doc);
    error.clear();
    return true;
}

} // namespace wof
