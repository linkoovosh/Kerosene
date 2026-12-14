// Kerosene - LinkoArts: what a LinkoArts online server turns off in this menu.
//
// LinkoArts' online mod (Kerosene Multi, LinkoArts' release) writes what the server it is on said into
// mods\Multi\status.ini, rewritten every second: its [account] section carries `locks=god,noclip,...` (the
// server's `welcome.locks`). Here that line is read once a second. A locked row shows a padlock and "disabled
// on the server", does nothing when picked, and its hotkey does nothing; what it had switched on is switched off.
// In solo play and on a server that locks nothing (a host's own) there is no such line and nothing changes; a
// status file older than five seconds (the online mod not running) locks nothing either.
//
// The ids: god (God Mode), noclip (Noclip, Ghost Observer, Detached Freecam), weapons (the Weapons page),
// teleport (the Teleport page, and the Waypoint and Undo Last Teleport hotkeys), wanted (Never Wanted, Police
// Ignore You, Clear, Set and Lock Wanted Level), spawn (the Spawner page: vehicles, peds, bodyguards).
//
// menu (the owner's decision of 14.12: no cheat menus on LinkoArts' servers) locks everything: the menu does not open
// (its key gives a short notice instead), no hotkey or key binding does anything, every other lock counts as on. When
// it comes, the menu shuts and what the menu had switched on goes back to its default, the player's and the world's
// own states too; Remember Options holds still meanwhile (nothing written, nothing restored), so what a player keeps
// for solo play stays in settings.ini and comes back once the game is off such a server.
#include "kerosene.h"

#include <set>

namespace serverlock {
namespace {
std::set<std::string> g_locks;
double g_next = 0;

// The modification time of `path` as seconds before now, or a large number when it can't be read.
double ageSeconds(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return 1e9;
    FILETIME now{};
    GetSystemTimeAsFileTime(&now);
    auto u = [](FILETIME t) { return (uint64_t(t.dwHighDateTime) << 32) | t.dwLowDateTime; };
    const uint64_t n = u(now), m = u(a.ftLastWriteTime);
    return n > m ? double(n - m) / 1e7 : 0.0;
}

// Switches off at once what a lock covers, when it was on.
void switchOff() {
    player::State& s = player::state();
    const player::State before = s;
    bool changed = false;
    if (locked("god") && s.god) { s.god = false; changed = true; }
    if (locked("wanted") && s.neverWanted) { s.neverWanted = false; changed = true; }
    if (locked("wanted") && s.policeIgnore) { s.policeIgnore = false; changed = true; }
    if (changed) player::applyOffs(before);
    if (locked("wanted")) player::unlockWanted();
    if (locked("noclip")) {
        if (noclip::active()) noclip::off();
        if (freecam::ghostOn()) freecam::ghost(false);
        if (freecam::active()) freecam::setActive(false);
    }
}
}  // namespace

std::set<std::string> parse(const std::vector<std::string>& lines) {
    std::set<std::string> out;
    bool account = false;
    for (const std::string& raw : lines) {
        const std::string line = util::trim(raw);
        if (!line.empty() && line[0] == '[') {
            account = line == "[account]";
            continue;
        }
        if (!account || line.rfind("locks=", 0) != 0) continue;
        std::string id;
        for (char c : line.substr(6) + ",") {
            if (c == ',') {
                if (!id.empty()) out.insert(id);
                id.clear();
            } else if (std::isalnum(static_cast<unsigned char>(c)) || c == '_') {
                id += char(std::tolower(static_cast<unsigned char>(c)));
            }
        }
    }
    return out;
}

void tick(double now) {
    if (now < g_next) return;
    g_next = now + 1.0;
    const std::wstring file = util::moduleDir() + L"Multi\\status.ini";
    std::set<std::string> locks;
    if (ageSeconds(file) < 5.0) locks = parse(util::readLines(file));
    if (locks != g_locks) {
        const bool wasMenu = g_locks.count("menu") > 0, isMenu = locks.count("menu") > 0;
        g_locks = locks;
        if (isMenu && !wasMenu) {
            ui::close();
            remember::hold(true);  // first: what remember keeps is not overwritten by the reset below
            player::reset();
            world::reset();
            util::log("serverlock: menu locked: the menu, its hotkeys and key bindings are off, its options at their defaults");
        } else if (wasMenu && !isMenu) {
            remember::hold(false);  // what the player keeps for solo play comes back
            util::log("serverlock: menu unlocked");
        }
        if (!locks.empty()) {
            std::string list;
            for (const std::string& l : locks) list += (list.empty() ? "" : ", ") + l;
            util::log("serverlock: the server turns off %s", list.c_str());
        } else {
            util::log("serverlock: nothing locked");
        }
    }
    if (!g_locks.empty()) switchOff();
}

bool locked(const std::string& id) { return !id.empty() && (g_locks.count(id) > 0 || g_locks.count("menu") > 0); }

bool any() { return !g_locks.empty(); }

bool gate(const std::string& id, const char* what) {
    if (!locked(id)) return true;
    util::notify("%s: %s", i18n::tr(what).c_str(), i18n::tr("disabled on the server").c_str());
    return false;
}
}  // namespace serverlock
