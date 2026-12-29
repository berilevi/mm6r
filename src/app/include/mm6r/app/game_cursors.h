#pragma once

#include "mm6r/data/exe_cursor.h"

#include <optional>

namespace mm6r::app {

struct GameCursors {
    std::optional<data::ExeCursor> arrow;
    std::optional<data::ExeCursor> target;

    // Without TARGET the game draws a cross over the normal pointer.
    // Without ARROW the normal pointer is the system default.
    [[nodiscard]] const data::ExeCursor* select(bool aiming) const {
        const auto& cursor = aiming && target ? target : arrow;
        return cursor ? &*cursor : nullptr;
    }
};

} // namespace mm6r::app
