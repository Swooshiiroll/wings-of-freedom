#include "core/launcher_ui.hpp"

#include <algorithm>

namespace wof {

LauncherLayout launcher_layout(int view_w, int view_h) noexcept {
    LauncherLayout l;
    const auto w = static_cast<float>(view_w);
    const auto h = static_cast<float>(view_h);
    l.buttons_y = h - 28.0f;
    l.panel_h = l.buttons_y - 6.0f - l.panel_y;
    l.rows_y = l.panel_y + 18.0f;
    l.check_y = l.panel_y + l.panel_h - 14.0f;
    l.rows = std::max(1, static_cast<int>((l.check_y - 4.0f - l.rows_y) / l.row_h));
    l.notes_x = l.list_x + l.list_w + 8.0f;
    l.notes_w = w - l.margin - l.notes_x;
    l.notes_y = l.panel_y + 32.0f;
    l.lines = std::max(1, static_cast<int>((l.panel_y + l.panel_h - 6.0f - l.notes_y) / l.line_h));
    // A little room on the right for the scroll bar.
    l.chars = std::max(1, static_cast<int>((l.notes_w - 20.0f) / 8.0f));
    return l;
}

} // namespace wof
