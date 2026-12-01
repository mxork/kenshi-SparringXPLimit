#include "StatLog.h"
#include "Groups.h"
#include "Kep.h"
#include "Settings.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/CharStats.h>
#include <kenshi/GameWorld.h>
#include <kenshi/Globals.h>
#include <kenshi/PlayerInterface.h>

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

// LogLine.h names stats by position
typedef char StatNamesMatchEnum[SXL_STAT_COUNT == STAT_END ? 1 : -1];

namespace
{
    const DWORD INTERVAL_MS = 2000;

    // Character pointers are only compared, never dereferenced after the call
    // that supplied them, so one that has since been freed is harmless.
    typedef std::pair<const Character*, int> StatKey;

    struct Pending
    {
        Pending() : kept(0) {}
        double kept; // total gain the hooked calls applied
    };

    std::map<StatKey, Pending> s_pending;
    std::vector<std::string> s_lines; // formatted, not yet written
    std::map<StatKey, float> s_last; // values at the previous summary
    DWORD s_lastTime = 0;

    // XP calls may not all come from the main loop's thread
    CRITICAL_SECTION s_lock;

    struct Lock
    {
        Lock() { EnterCriticalSection(&s_lock); }
        ~Lock() { LeaveCriticalSection(&s_lock); }
    };

    void summarise()
    {
        Lock lock;
        // queued lines go out even if logging has since been turned off
        for (size_t i = 0; i < s_lines.size(); ++i)
            DebugLog(s_lines[i]);
        s_lines.clear();

        if (!g_settings.logChanges || !ou || !ou->player)
        {
            s_pending.clear();
            s_last.clear();
            return;
        }

        const lektor<Character*>& characters = ou->player->playerCharacters;
        if (s_last.empty() && characters.size() > 0)
            DebugLog("SparringXPLimit: stat logging active");

        for (uint32_t c = 0; c < characters.size(); ++c)
        {
            Character* who = characters[c];
            CharStats* stats = who ? who->getStats() : NULL;
            if (!stats)
                continue;
            for (int i = STAT_NONE + 1; i < STAT_END; ++i)
            {
                if (!isCovered(static_cast<StatsEnumerated>(i)))
                    continue;
                StatKey key(who, i);
                float now = stats->getStatRef(static_cast<StatsEnumerated>(i));
                std::map<StatKey, float>::iterator last = s_last.find(key);
                if (last != s_last.end() && last->second != now)
                {
                    double unhooked = static_cast<double>(now) - last->second;
                    std::map<StatKey, Pending>::const_iterator pending = s_pending.find(key);
                    if (pending != s_pending.end())
                        unhooked -= pending->second.kept;
                    if (std::fabs(unhooked) > 0.0001)
                        DebugLog(formatUnhooked(who->getName(), i, unhooked));
                }
                s_last[key] = now;
            }
        }
        s_pending.clear();
    }

    void (*mainLoop_orig)(GameWorld*, float);
    void mainLoop_hook(GameWorld* self, float time)
    {
        mainLoop_orig(self, time);
        DWORD now = GetTickCount();
        if (now - s_lastTime >= INTERVAL_MS)
        {
            s_lastTime = now;
            summarise();
        }
    }
}

void recordSettings()
{
    // remembers what was last queued, so only real changes are written
    static std::string last;
    static bool wasLogging = false;

    Lock lock;
    std::string line = formatSettings(g_settings.limitAttributes, g_settings.limitCombat,
        g_settings.limitWeapons, g_settings.limitRanged, kepRangedDodge(),
        g_settings.capRatioPercent / 100.0f,
        g_settings.maxSkill,
        g_settings.logChanges);
    if ((g_settings.logChanges || wasLogging) && line != last)
    {
        s_lines.push_back(line);
        last = line;
    }
    wasLogging = g_settings.logChanges;
}

void recordXpCall(const Character* who, const XpRecord& record)
{
    Lock lock;
    s_lines.push_back(formatCall(record));
    Pending& pending = s_pending[StatKey(who, record.stat)];
    pending.kept += static_cast<double>(record.kept) - record.before;
}

void recordLine(const std::string& line)
{
    Lock lock;
    s_lines.push_back(line);
}

void installStatLog()
{
    InitializeCriticalSection(&s_lock);
    recordSettings(); // the starting settings
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&GameWorld::_NV_mainLoop_GPUSensitiveStuff), mainLoop_hook, &mainLoop_orig))
        ErrorLog("SparringXPLimit: could not hook the main loop; stat summaries are off");
}
