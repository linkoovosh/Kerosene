// Kerosene - the worn look's watcher, outside the game:
//   cl /nologo /std:c++17 /EHsc /Isrc tests\unit\lookwatch_test.cpp && lookwatch_test.exe
#include "lookwatch.h"

#include <cstdio>

static int failed = 0;
static void check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok) ++failed;
}

int main() {
    using V = std::vector<uint64_t>;
    const uint64_t head = 1, body = 2, hair = 3, style = 9;
    {   // An ambient model's look is known by its hair alone.
        V expect{hair};
        check(lookwatch::stays(expect, {head, body, hair}), "the look as it was put on: on");
        check(!lookwatch::stays(expect, {head, body, style}), "a hairstyle over it, not let go: taken for undone (the fault)");
        lookwatch::letGo(expect, {hair});
        check(lookwatch::stays(expect, {head, body, style}), "a hairstyle over it, its own hair let go: on, not put back");
        check(lookwatch::stays(expect, {head, body}), "the hairstyle off again: on");
    }
    {   // A look with a head and a body of its own is still watched.
        V expect{head, body, hair};
        lookwatch::letGo(expect, {hair});
        check(expect == V({head, body}), "only the replaced piece is let go");
        check(lookwatch::stays(expect, {head, body, style}), "head and body on: on");
        check(!lookwatch::stays(expect, {head, 20, style}), "half of it gone: put back");
        check(!lookwatch::stays(expect, {10, 20, 30}), "the game undid it: put back");
    }
    {   // Nothing let go: nothing changes.
        V expect{head, hair};
        lookwatch::letGo(expect, {});
        lookwatch::letGo(expect, {77});
        check(expect == V({head, hair}), "a piece that is not the look's: nothing changes");
    }
    {   // A new model comes in a look the game dealt it (40, 41, 42), then the one asked for lands (22.12, m_office 25).
        const V settled{head, hair}, seen{40, 41, 42, head, hair};
        const V expect = lookwatch::expected(settled, seen, {}, {head, hair});
        check(!lookwatch::stays(seen, {head, hair}), "the passing pieces counted: a look that is on reads as gone (the fault)");
        check(lookwatch::stays(expect, {head, hair}), "only the settled ones: on");
        check(!lookwatch::stays(expect, {40, 41, 42}), "the dealt look back: put back");
        check(lookwatch::expected({}, seen, {}, {}) == seen, "undone at once: known by the ones seen");
        check(lookwatch::expected({}, {}, {head, hair, 40}, {head, hair}) == V({head, hair}), "put back while on: still watched");
        check(lookwatch::expected({}, {}, {}, {head}).empty(), "a look with nothing of its own: nothing to watch");
    }
    std::printf(failed ? "%d failed\n" : "all passed\n", failed);
    return failed ? 1 : 0;
}
