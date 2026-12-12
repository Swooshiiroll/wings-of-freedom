#include "core/notes_text.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include "core/text.hpp"

namespace wof {
namespace {

// Latin-1's letters U+00C0 to U+00FF without their accents ('?' where there's no plain one).
constexpr std::string_view kLatin1 = "AAAAAAACEEEEIIII"  // C0-CF
                                     "DNOOOOOxOUUUUYTs"  // D0-DF (D7 is ×, DF ß is done apart)
                                     "aaaaaaaceeeeiiii"  // E0-EF
                                     "dnooooo/ouuuuyty"; // F0-FF (F7 is ÷)

std::string plain_char(std::uint32_t cp) {
    if (cp == '\t') {
        return " ";
    }
    if (cp == '\n' || cp == '\r') {
        return std::string(1, static_cast<char>(cp)); // line breaks stay
    }
    if (cp < 0x20u || cp == 0x7Fu) {
        return {}; // other control characters go
    }
    if (cp >= 0x20u && cp < 0x7Fu) {
        return std::string(1, static_cast<char>(cp));
    }
    if (cp == 0xDFu) {
        return "ss";
    }
    if (cp >= 0xC0u && cp <= 0xFFu) {
        return std::string(1, kLatin1[cp - 0xC0u]);
    }
    switch (cp) {
    case 0xA0u: // no-break space
    case 0x2009u:
    case 0x202Fu:
        return " ";
    case 0x2010u: // hyphens, dashes and minus
    case 0x2011u:
    case 0x2012u:
    case 0x2013u:
    case 0x2014u:
    case 0x2212u:
        return "-";
    case 0x2018u: // curly quotes
    case 0x2019u:
    case 0x2032u:
        return "'";
    case 0x201Cu:
    case 0x201Du:
    case 0x2033u:
        return "\"";
    case 0x2026u:
        return "...";
    case 0x2022u: // bullet
    case 0x00B7u:
        return "-";
    case 0x2192u:
        return "->";
    case 0x2190u:
        return "<-";
    case 0x00B0u:
        return " deg";
    case 0x00BDu:
        return "1/2";
    case 0x00BCu:
        return "1/4";
    case 0x00BEu:
        return "3/4";
    default:
        return "?";
    }
}

// A logical piece of the notes: a heading, a list item, a paragraph or a gap.
struct Block {
    enum class Kind : std::uint8_t { Heading, Item, Para, Gap };
    Kind kind = Kind::Para;
    int level = 0; // a list item's nesting
    std::string text;
};

// Drops ** and __, backticks, and link and image addresses: [words](url) keeps the words.
std::string inline_plain(std::string_view s) {
    std::string out;
    out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if ((c == '*' || c == '_') && i + 1 < s.size() && s[i + 1] == c) {
            ++i; // bold
            continue;
        }
        if (c == '`') {
            continue;
        }
        if (c == '!' && i + 1 < s.size() && s[i + 1] == '[') {
            continue; // an image: keep its words
        }
        if (c == ']' && i + 1 < s.size() && s[i + 1] == '(') {
            const auto close = s.find(')', i + 2);
            if (close != std::string_view::npos) {
                i = close; // the address goes
                continue;
            }
        }
        if (c == '[' && s.find("](", i) != std::string_view::npos) {
            continue; // a link's opening bracket
        }
        out.push_back(c);
    }
    return out;
}

std::string upper(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; });
    return s;
}

// Words wrapped to `width`; a word longer than a line is cut.
std::vector<std::string> wrap_words(std::string_view s, std::size_t width) {
    std::vector<std::string> lines;
    std::string line;
    std::size_t at = 0;
    while (at < s.size()) {
        while (at < s.size() && s[at] == ' ') {
            ++at;
        }
        if (at >= s.size()) {
            break;
        }
        const auto space = s.find(' ', at);
        std::string_view word = s.substr(at, space == std::string_view::npos ? s.npos : space - at);
        at = space == std::string_view::npos ? s.size() : space;
        if (!line.empty() && line.size() + 1 + word.size() > width) {
            lines.push_back(line);
            line.clear();
        }
        while (word.size() > width) {
            if (!line.empty()) {
                lines.push_back(line);
                line.clear();
            }
            lines.emplace_back(word.substr(0, width));
            word.remove_prefix(width);
        }
        if (!word.empty()) {
            line += (line.empty() ? "" : " ") + std::string(word);
        }
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

std::vector<Block> blocks_of(std::string_view markdown) {
    std::vector<Block> blocks;
    const auto gap = [&]() {
        if (!blocks.empty() && blocks.back().kind != Block::Kind::Gap) {
            blocks.push_back({Block::Kind::Gap, 0, {}});
        }
    };
    std::string_view left = markdown;
    while (!left.empty()) {
        const auto nl = left.find('\n');
        std::string_view raw = left.substr(0, nl);
        left = nl == std::string_view::npos ? std::string_view{} : left.substr(nl + 1);
        if (!raw.empty() && raw.back() == '\r') {
            raw.remove_suffix(1);
        }
        const auto first = raw.find_first_not_of(' ');
        const std::string_view body = trim(raw);
        if (body.empty() || body.find_first_not_of("-*_") == std::string_view::npos) {
            gap(); // a blank line, or a rule (---)
            continue;
        }
        if (body.starts_with('#')) {
            const auto words = body.find_first_not_of('#');
            gap();
            blocks.push_back({Block::Kind::Heading, 0,
                              upper(inline_plain(trim(body.substr(
                                  words == std::string_view::npos ? body.size() : words))))});
            gap();
            continue;
        }
        const bool item = body.size() > 1 && (body[0] == '-' || body[0] == '*' || body[0] == '+') &&
                          body[1] == ' ';
        if (item) {
            blocks.push_back({Block::Kind::Item, static_cast<int>(first / 2),
                              inline_plain(trim(body.substr(2)))});
            continue;
        }
        // Anything else carries on the item or paragraph before it, or starts a paragraph.
        if (!blocks.empty() &&
            (blocks.back().kind == Block::Kind::Item || blocks.back().kind == Block::Kind::Para)) {
            blocks.back().text += " " + inline_plain(body);
        } else {
            blocks.push_back({Block::Kind::Para, 0, inline_plain(body)});
        }
    }
    while (!blocks.empty() && blocks.back().kind == Block::Kind::Gap) {
        blocks.pop_back();
    }
    return blocks;
}

} // namespace

std::string plain_ascii(std::string_view utf8) {
    std::string out;
    out.reserve(utf8.size());
    std::size_t i = 0;
    while (i < utf8.size()) {
        const auto b = static_cast<unsigned char>(utf8[i]);
        std::uint32_t cp = 0;
        std::size_t len = 1;
        if (b < 0x80u) {
            cp = b;
        } else if ((b & 0xE0u) == 0xC0u) {
            cp = b & 0x1Fu;
            len = 2;
        } else if ((b & 0xF0u) == 0xE0u) {
            cp = b & 0x0Fu;
            len = 3;
        } else if ((b & 0xF8u) == 0xF0u) {
            cp = b & 0x07u;
            len = 4;
        } else {
            out.push_back('?'); // not UTF-8
            ++i;
            continue;
        }
        bool ok = i + len <= utf8.size();
        for (std::size_t k = 1; ok && k < len; ++k) {
            const auto c = static_cast<unsigned char>(utf8[i + k]);
            ok = (c & 0xC0u) == 0x80u;
            cp = (cp << 6u) | (c & 0x3Fu);
        }
        if (!ok) {
            out.push_back('?');
            ++i;
            continue;
        }
        out += plain_char(cp);
        i += len;
    }
    return out;
}

std::string change_log(std::string_view markdown) {
    constexpr std::string_view kHeading = "## Change log";
    const std::size_t at = markdown.find(kHeading);
    if (at == std::string_view::npos) {
        return std::string(markdown);
    }
    const std::size_t from = at + kHeading.size();
    const std::size_t to = markdown.find("\n## ", from);
    return std::string(
        markdown.substr(from, to == std::string_view::npos ? std::string_view::npos : to - from));
}

std::vector<std::string> notes_lines(std::string_view markdown, int chars) {
    const auto width = static_cast<std::size_t>(std::max(chars, 8));
    std::vector<std::string> out;
    for (const Block& b : blocks_of(plain_ascii(markdown))) {
        switch (b.kind) {
        case Block::Kind::Gap:
            out.emplace_back();
            break;
        case Block::Kind::Heading:
        case Block::Kind::Para:
            for (std::string& line : wrap_words(b.text, width)) {
                out.push_back(std::move(line));
            }
            break;
        case Block::Kind::Item: {
            const std::size_t indent =
                std::min<std::size_t>(static_cast<std::size_t>(b.level) * 2, width / 2);
            const std::string lead(indent, ' ');
            const std::vector<std::string> lines = wrap_words(b.text, width - indent - 2);
            for (std::size_t i = 0; i < lines.size(); ++i) {
                out.push_back(lead + (i == 0 ? "- " : "  ") + lines[i]);
            }
            if (lines.empty()) {
                out.push_back(lead + "-");
            }
            break;
        }
        }
    }
    return out;
}

} // namespace wof
