#include "mm6r/app/game_cursors.h"

#include <doctest/doctest.h>

TEST_CASE("GameCursors switches between the arrow and the spell target independently") {
    mm6r::app::GameCursors cursors;
    CHECK(cursors.select(false) == nullptr);
    CHECK(cursors.select(true) == nullptr);

    cursors.arrow.emplace();
    CHECK(cursors.select(false) == &*cursors.arrow);
    CHECK(cursors.select(true) == &*cursors.arrow);

    cursors.target.emplace();
    CHECK(cursors.select(true) == &*cursors.target);
    CHECK(cursors.select(false) == &*cursors.arrow);

    cursors.arrow.reset();
    CHECK(cursors.select(false) == nullptr);
    CHECK(cursors.select(true) == &*cursors.target);
}
