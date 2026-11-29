#include "StatLog.h"
#include "Settings.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/CharStats.h>
#include <kenshi/GameWorld.h>
#include <kenshi/Globals.h>
#include <kenshi/PlayerInterface.h>

#include <cmath>
#include <map>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

namespace
{
    const DWORD INTERVAL_MS = 2000;

    // Character pointers are only compared, never dereferenced after the call
    // that supplied them, so one that has since been freed is harmless.
    typedef std::pair<const Character*, int> StatKey;

    struct Calls
    {
        Calls() : count(0), game(0), kept(0), cap(0) {}
        int count;
        double game; // total gain the game tried to award
        double kept; // total gain actually applied
        float cap;
    };

    struct Pending
    {
        std::string name;
        std::map<std::string, Calls> bySource;
    };

    std::map<StatKey, Pending> s_pending;
    std::map<StatKey, float> s_last; // values at the previous summary
    DWORD s_lastTime = 0;

    // XP calls may not all come from the main loop's thread
    CRITICAL_SECTION s_lock;

    struct Lock
    {
        Lock() { EnterCriticalSection(&s_lock); }
        ~Lock() { LeaveCriticalSection(&s_lock); }
    };

    void write(const std::string& name, int stat, const float* before, float after,
        const Pending* pending, double unhooked)
    {
        std::ostringstream out;
        out.precision(7);
        out << "SparringXPLimit: char=\"" << name << "\" stat="
            << CharStats::getStatName(static_cast<StatsEnumerated>(stat));
        if (before)
            out << " before=" << *before << " after=" << after;
        else
            out << " after=" << after;
        if (pending)
        {
            std::map<std::string, Calls>::const_iterator it;
            for (it = pending->bySource.begin(); it != pending->bySource.end(); ++it)
                out << " | " << it->first << " calls=" << it->second.count
                    << " game=" << it->second.game << " kept=" << it->second.kept
                    << " cap=" << it->second.cap;
        }
        if (std::fabs(unhooked) > 0.0001)
            out << " | UNHOOKED change=" << unhooked;
        DebugLog(out.str());
    }

    void summarise()
    {
        Lock lock;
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
                StatKey key(who, i);
                float now = stats->getStatRef(static_cast<StatsEnumerated>(i));
                std::map<StatKey, float>::iterator last = s_last.find(key);
                std::map<StatKey, Pending>::iterator pending = s_pending.find(key);

                if (last != s_last.end() && last->second != now)
                {
                    double unhooked = static_cast<double>(now) - last->second;
                    if (pending != s_pending.end())
                    {
                        std::map<std::string, Calls>::const_iterator it;
                        for (it = pending->second.bySource.begin(); it != pending->second.bySource.end(); ++it)
                            unhooked -= it->second.kept;
                    }
                    write(who->getName(), i, &last->second, now,
                        pending != s_pending.end() ? &pending->second : NULL, unhooked);
                    if (pending != s_pending.end())
                        s_pending.erase(pending);
                }
                s_last[key] = now;
            }
        }

        // calls whose stat did not move, e.g. fully capped
        std::map<StatKey, Pending>::const_iterator rest;
        for (rest = s_pending.begin(); rest != s_pending.end(); ++rest)
        {
            std::map<StatKey, float>::const_iterator last = s_last.find(rest->first);
            if (last != s_last.end())
                write(rest->second.name, rest->first.second, NULL, last->second, &rest->second, 0);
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

void recordXpCall(Character* who, Character* partner, const char* source,
    StatsEnumerated stat, float before, float game, float kept, float cap)
{
    std::string label(source);
    if (partner)
        label += " sparring \"" + partner->getName() + "\"";
    else
        label += " (not sparring)";

    Lock lock;
    Pending& pending = s_pending[StatKey(who, stat)];
    pending.name = who->getName();
    Calls& calls = pending.bySource[label];
    ++calls.count;
    calls.game += static_cast<double>(game) - before;
    calls.kept += static_cast<double>(kept) - before;
    calls.cap = cap;
}

void installStatLog()
{
    InitializeCriticalSection(&s_lock);
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&GameWorld::_NV_mainLoop_GPUSensitiveStuff), mainLoop_hook, &mainLoop_orig))
        ErrorLog("SparringXPLimit: could not hook the main loop; stat summaries are off");
}
