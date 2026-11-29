#include "Hooks.h"
#include "Groups.h"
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

    // whether the player has the limit switched on for this covered stat
    bool isLimitOn(StatsEnumerated stat)
    {
        if (isAttribute(stat))
            return g_settings.limitAttributes;
        return isCombatSkill(stat) ? g_settings.limitCombat : g_settings.limitWeapons;
    }

    // The partner's stat that ours is measured against, following the game's
    // stronger opponent logic (https://kenshi.wiki/stronger-opponent-logic).
    // Stats it says nothing about are measured against the same stat.
    StatsEnumerated opposingStat(StatsEnumerated stat, CharStats* partner)
    {
        bool attacking = stat == STAT_MELEE_ATTACK || stat == STAT_MARTIALARTS
            || isWeaponSkill(stat);
        bool defending = stat == STAT_MELEE_DEFENCE || stat == STAT_DODGE;
        if (!attacking && !defending)
            return stat;
        if (partner->isUnarmed())
            return STAT_MARTIALARTS;
        return attacking ? STAT_MELEE_DEFENCE : STAT_MELEE_ATTACK;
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
            if (!g_settings.limitAttributes && !g_settings.limitCombat && !g_settings.limitWeapons
                && !g_settings.logChanges)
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
                if (!isCovered(stat))
                    continue;
                float* ref = &stats->getStatRef(stat);
                // should two stats share one float, adjust it only once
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
                float ratio = g_settings.capRatioPercent / 100.0f;
                StatsEnumerated against = ids_[i];
                bool unarmed = false;
                float theirs = 0;
                float cap = 0;
                if (partner_)
                {
                    CharStats* other = partner_->getStats();
                    unarmed = other->isUnarmed();
                    against = opposingStat(ids_[i], other);
                    // Our own unmodified value is the one from before this award.
                    theirs = other->getStat(against, true);
                    cap = sparCap(old_[i], theirs, ratio, g_settings.maxSkill);
                    if (isLimitOn(ids_[i]))
                        *refs_[i] = limitStat(old_[i], raw, cap);
                }
                if (g_settings.logChanges)
                {
                    XpRecord record = { stats_->me->getName(),
                        partner_ ? partner_->getName() : std::string(), source_, ids_[i],
                        against, unarmed, isLimitOn(ids_[i]), ratio, g_settings.maxSkill,
                        old_[i], raw, *refs_[i], theirs, cap };
                    recordXpCall(stats_->me, record);
                }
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
    INSTALL(xpGeneral)
}
