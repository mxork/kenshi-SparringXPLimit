// Prints log lines as the plugin would, for check_log.py to read.
#include "../src/LogLine.h"
#include "../src/Limit.h"
#include <cstdio>

// stat numbers are positions in StatsEnumerated
static void call(int stat, int against, bool unarmed, bool on, float ratio,
    float before, float game, float theirs, const char* partner,
    const char* source = "xpMelee", int shot = 0)
{
    float cap = *partner ? sparCap(before, theirs, ratio, 101.0f) : 0;
    float kept = *partner && on ? limitStat(before, game, cap) : game;
    XpRecord r = { "A \"quoted\" name\\", partner, source, stat, against, unarmed, on,
        ratio, 101.0f, before, game, kept, theirs, cap, shot };
    std::puts(("12.345 " + formatCall(r)).c_str());
}

static void settings(bool attributes, float ratio, bool vsDodge = false)
{
    std::puts(("12.345 " + formatSettings(attributes, true, true, true, vsDodge, ratio, 101.0f, true)).c_str());
}

int main()
{
    settings(true, 1.0f);
    call(2, 19, false, true, 1.0f, 12.3456f, 12.4f, 40.5f, "B");   // attack vs defence
    settings(true, 1.5f);
    call(19, 2, false, true, 1.5f, 40.5f, 40.52f, 12.3456f, "B");  // leader, above 1x
    settings(true, 1.0f);
    call(32, 30, true, true, 1.0f, 55.0f, 55.1f, 20.0f, "B");      // unarmed partner: blocked
    call(30, 30, true, true, 1.0f, 10.0f, 10.1f, 25.0f, "B");      // both unarmed: arts vs arts
    settings(true, 2.0f);
    call(25, 19, false, true, 2.0f, 99.0f, 99.5f, 90.0f, "B");     // maximum skill
    settings(false, 1.0f);
    call(1, 1, false, false, 1.0f, 30.0f, 30.01f, 10.0f, "B");     // switched off
    call(2, 2, false, true, 1.0f, 5.0f, 5.2f, 0.0f, "");           // not sparring
    settings(true, 1.0f);
    call(35, 35, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B");     // crossbows vs crossbows
    call(11, 11, false, true, 1.0f, 40.0f, 40.2f, 30.0f, "B");     // turrets: blocked
    call(24, 24, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B");     // perception
    call(32, 35, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B", "xpDodgeEvent", 35); // dodging a bolt
    call(19, 35, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B", "xpMelee", 35); // hit by a bolt
    call(21, 21, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B", "xpMelee", 35); // attribute: same stat
    settings(true, 1.0f, true);
    call(35, 32, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B");     // crossbows vs dodge
    call(24, 24, false, true, 1.0f, 10.0f, 10.2f, 30.0f, "B");     // perception unaffected
    DodgeRecord dodge = { "A", "B", 25.0f, true, true, 35, 1.0f, 2.0f, 25.0f, 3.0f, false };
    std::puts(("12.345 " + formatDodge(dodge)).c_str());
    dodge.from.clear();
    std::puts(("12.345 " + formatDodge(dodge)).c_str());
    std::puts(("12.345 " + formatShot("B", "A", "A", "C", 35, true, true)).c_str());
    std::puts(("12.345 " + formatShot("B", "A", "", "", 11, false, false)).c_str());
    std::puts(("12.345 " + formatFired("B", "A", 11)).c_str());
    std::puts(("12.345 " + formatFired("B", "", 35)).c_str());
    std::puts(("12.345 " + formatUnhooked("B", 1, 0.25)).c_str());
    return 0;
}
