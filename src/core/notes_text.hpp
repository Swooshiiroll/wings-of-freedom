#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace wof {

// A release's notes for the launcher's panel (design/launcher.md, Release notes). The notes are
// Markdown (the CHANGELOG section the release workflow publishes): heading, bold and code marks
// are dropped, links keep their words, and the text is wrapped to the panel. Pure.

// UTF-8 into what the 8 x 8 font draws (printable ASCII): dashes become -, curly quotes straight
// ones, an ellipsis ..., accented letters plain ones, × x; anything else ?. Tabs are spaces; line
// breaks stay, and other control characters go.
[[nodiscard]] std::string plain_ascii(std::string_view utf8);

// The part of a release's notes the panel shows: what's under "## Change log", up to the next
// "## " heading. Notes without one (builds from before it) are shown whole.
[[nodiscard]] std::string change_log(std::string_view markdown);

// The notes as lines of at most `chars` characters: headings in capitals after a blank line,
// list items as "- " with their wrapped lines hanging under the text (nested lists indented two
// more), paragraphs joined and wrapped, runs of blank lines kept to one.
[[nodiscard]] std::vector<std::string> notes_lines(std::string_view markdown, int chars);

} // namespace wof
