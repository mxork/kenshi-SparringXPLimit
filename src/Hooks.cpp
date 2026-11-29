#include "Hooks.h"
#include "Limit.h"
#include "Settings.h"
#include "StatLog.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/Character.h>
#include <kenshi/CharStats.h>
#include <kenshi/Damages.h>
#include <kenshi/Enums.h>
#include <kenshi/util/hand.h>

namespace
{
    // An XP function may call another hooked one. Only the outermost call
    // adjusts, otherwise the rate would be applied twice.
    __declspec(thread) int t_depth = 0;

    // The partner of a character's current attack, for XP calls with no target.
    Character* attackPartner(Character* me)
    {
        if (!me || !me->isInCombatMode(true, false))
            return NULL;
        return me->getAttackTarget().getCharacter();
    }

    // Ranged sparring does not exist, so these only rise from real shooting,
    // including a stray bolt that hits another player character. Never limit them.
    bool isRangedStat(StatsEnumerated stat)
    {
        return stat == STAT_FRIENDLY_FIRE // "Precision Shooting"
            || stat == STAT_CROSSBOWS || stat == STAT_TURRETS || stat == STAT_PERCEPTION;
    }

    // Declared around each original call: snapshots in the constructor,
    // limits and records whatever changed in the destructor.
    class XpScope
    {
    public:
        XpScope(CharStats* stats, Character* partner, const char* source)
            : stats_(NULL), partner_(NULL), source_(source), count_(0)
        {
            if (t_depth++ != 0 || !stats || !stats->me)
                return;
            if (!g_settings.enabled && !g_settings.logChanges)
                return;
            if (!stats->me->isPlayerCharacter())
                return;
            if (partner && partner != stats->me && partner->isPlayerCharacter() && partner->getStats())
                partner_ = partner;
            // when logging, also watch calls the limit does not apply to
            if (!partner_ && !g_settings.logChanges)
                return;
            stats_ = stats;

            for (int i = STAT_NONE + 1; i < STAT_END; ++i)
            {
                StatsEnumerated stat = static_cast<StatsEnumerated>(i);
                float* ref = &stats->getStatRef(stat);
                // several enum values may share one float; adjust it only once
                bool seen = false;
                for (int j = 0; j < count_ && !seen; ++j)
                    seen = refs_[j] == ref;
                if (seen)
                    continue;
                ids_[count_] = stat;
                refs_[count_] = ref;
                old_[count_] = *ref;
                ++count_;
            }
        }

        ~XpScope()
        {
            --t_depth;
            if (!stats_)
                return;
            for (int i = 0; i < count_; ++i)
            {
                float raw = *refs_[i];
                if (raw == old_[i])
                    continue;
                Character* partner = isRangedStat(ids_[i]) ? NULL : partner_;
                float cap = 0;
                if (partner)
                {
                    // Our own unmodified value is the one from before this award.
                    float theirs = partner->getStats()->getStat(ids_[i], true);
                    cap = sparCap(old_[i], theirs, g_settings.capRatioPercent / 100.0f, g_settings.maxSkill);
                    if (g_settings.enabled)
                        *refs_[i] = limitStat(old_[i], raw, cap);
                }
                if (g_settings.logChanges)
                    recordXpCall(stats_->me, partner, source_, ids_[i], old_[i], raw, *refs_[i], cap);
            }
        }

    private:
        CharStats* stats_;
        Character* partner_;
        const char* source_;
        int count_;
        StatsEnumerated ids_[STAT_END];
        float* refs_[STAT_END];
        float old_[STAT_END];
    };

    Character* partnerOf(CharStats* stats)
    {
        return stats ? attackPartner(stats->me) : NULL;
    }

    void (*xpMelee_orig)(CharStats*, CharStats::DeadTimeState, Character*, const Damages&);
    void xpMelee_hook(CharStats* self, CharStats::DeadTimeState what, Character* target, const Damages& damage)
    {
        XpScope scope(self, target, "xpMelee");
        xpMelee_orig(self, what, target, damage);
    }

#define XP_HOOK(name, params, args)                          \
    void (*name##_orig) params;                              \
    void name##_hook params                                  \
    {                                                        \
        XpScope scope(self, partnerOf(self), #name);         \
        name##_orig args;                                    \
    }

    XP_HOOK(xpDodgeEvent, (CharStats* self, float skill, bool ok), (self, skill, ok))
    XP_HOOK(xpStat_eventBased, (CharStats* self, StatsEnumerated st, float amount), (self, st, amount))
    XP_HOOK(xpStat_timeBased, (CharStats* self, StatsEnumerated st), (self, st))
    XP_HOOK(xpToughness_RagdollEvent, (CharStats* self), (self))
    XP_HOOK(xpToughness_GetUpEvent, (CharStats* self), (self))
    XP_HOOK(xpToughness_PunchSomething, (CharStats* self, HitMaterialType mat), (self, mat))
    XP_HOOK(xpMassCombat, (CharStats* self), (self))
    XP_HOOK(xpRunning, (CharStats* self, float time, float speed), (self, time, speed))
    XP_HOOK(xpGeneral, (CharStats* self, float time, float mult, StatsEnumerated what), (self, time, mult, what))
}

#define INSTALL(name)                                                                  \
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(                                      \
            KenshiLib::GetRealAddress(&CharStats::name), name##_hook, &name##_orig))   \
        ErrorLog("SparringXPLimit: could not hook " #name);

void installXpHooks()
{
    INSTALL(xpMelee)
    INSTALL(xpDodgeEvent)
    INSTALL(xpStat_eventBased)
    INSTALL(xpStat_timeBased)
    INSTALL(xpToughness_RagdollEvent)
    INSTALL(xpToughness_GetUpEvent)
    INSTALL(xpToughness_PunchSomething)
    INSTALL(xpMassCombat)
    INSTALL(xpRunning)
    INSTALL(xpGeneral)
}
