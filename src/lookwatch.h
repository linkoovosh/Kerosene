// Kerosene - the worn look's watcher (Keep It On): how it tells that a look is still on, apart from the game.
// Checked by tests/unit/lookwatch_test.cpp.
#pragma once
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace lookwatch {
// Is the look still on? More than half of its head / body / hair pieces are (a piece the two looks share doesn't keep a
// replaced head "on"). Nothing expected: it brought none of its own, so there is nothing to tell it by.
inline bool stays(const std::vector<uint64_t>& expect, const std::vector<uint64_t>& now) {
    if (expect.empty()) return true;
    size_t present = 0;
    for (uint64_t d : expect)
        if (std::find(now.begin(), now.end(), d) != now.end()) ++present;
    return present * 2 > expect.size();
}
// The pieces to look for after a dressing: those of the settled look (`settled`), not the ones that only passed by while it
// landed (`seen`: the game deals a new model a look of its own first, and counted here that one's pieces made more than
// half, so a look that was on read as gone). The game undid it at once (nothing of its own settled): the ones seen.
// Nothing new at all, on a put-back: the look was on already, so what was looked for still is, as far as it's on.
inline std::vector<uint64_t> expected(const std::vector<uint64_t>& settled, const std::vector<uint64_t>& seen,
                                      const std::vector<uint64_t>& last, const std::vector<uint64_t>& now) {
    if (!settled.empty()) return settled;
    if (!seen.empty()) return seen;
    std::vector<uint64_t> still;
    for (uint64_t d : last)
        if (std::find(now.begin(), now.end(), d) != now.end()) still.push_back(d);
    return still;
}
// Pieces the player replaced: no longer looked for.
inline void letGo(std::vector<uint64_t>& expect, const std::vector<uint64_t>& defs) {
    expect.erase(std::remove_if(expect.begin(), expect.end(), [&defs](uint64_t d) { return std::find(defs.begin(), defs.end(), d) != defs.end(); }),
                 expect.end());
}
}  // namespace lookwatch
