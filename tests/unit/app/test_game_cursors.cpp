#include "mm6r/app/game_cursors.h"

#include <doctest/doctest.h>

TEST_CASE("GameCursors switches between the arrow and the spell target independently") {
    mm6r::app::GameCursors cursors;
    CHECK(cursors.select(false, false) == nullptr);
    CHECK(cursors.select(true, false) == nullptr);

    cursors.arrow.emplace();
    CHECK(cursors.select(false, false) == &*cursors.arrow);
    CHECK(cursors.select(true, false) == &*cursors.arrow);

    cursors.target.emplace();
    CHECK(cursors.select(true, false) == &*cursors.target);
    CHECK(cursors.select(false, false) == &*cursors.arrow);

    cursors.arrow.reset();
    CHECK(cursors.select(false, false) == nullptr);
    CHECK(cursors.select(true, false) == &*cursors.target);
}

TEST_CASE("GameCursors: the system pointer chosen leaves the arrow out, not the spell target") {
    mm6r::app::GameCursors cursors;
    cursors.arrow.emplace();
    CHECK(cursors.select(false, true) == nullptr);
    CHECK(cursors.select(true, true) == nullptr); // the cross drawn over the system pointer
    cursors.target.emplace();
    CHECK(cursors.select(true, true) == &*cursors.target);
    CHECK(cursors.select(false, true) == nullptr);
}
