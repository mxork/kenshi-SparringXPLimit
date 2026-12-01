#include "Hooks.h"
#include "Groups.h"
#include "Kep.h"
#include "Limit.h"
#include "Ranged.h"
#include "Settings.h"
#include "StatLog.h"

#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/Character.h>
#include <kenshi/CharStats.h>
#include <kenshi/Damages.h>
#include <kenshi/Enums.h>
class GunClassPersonal; // GunClass.h uses it before declaring it
#include <kenshi/GunClass.h>
#include <kenshi/combat/CombatClass.h>
#include <kenshi/combat/RangedCombatClass.h>
#include <kenshi/util/hand.h>

namespace
{
    // An XP function may call another hooked one. Only the outermost call
    // adjusts, otherwise the rate would be applied twice.
    __declspec(thread) int t_depth = 0;

    // The bolt hit and the melee hit being processed on this thread, if any. XP
    // calls made meanwhile are about that attacker, whoever the victim is
    // otherwise fighting.
    struct Shot
    {
        Character* victim;
        Character* attacker;
        Character* partner;   // the attacker if this counts as sparring
        StatsEnumerated stat; // crossbows or turrets
    };
    struct Swing
    {
        Character* victim;
        Character* attacker;
    };
    __declspec(thread) Shot t_shot = { NULL, NULL, NULL, STAT_NONE };
    __declspec(thread) Swing t_swing = { NULL, NULL };

    bool beingShot(Character* who)
    {
        return who && t_shot.victim == who && t_shot.stat != STAT_NONE;
    }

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
        if (isCombatSkill(stat))
            return g_settings.limitCombat;
        return isRangedSkill(stat) ? g_settings.limitRanged : g_settings.limitWeapons;
    }

    // The partner's stat that ours is measured against, following the game's
    // stronger opponent logic (https://kenshi.wiki/stronger-opponent-logic).
    // Stats it says nothing about are measured against the same stat.
    StatsEnumerated opposingStat(StatsEnumerated stat, CharStats* partner)
    {
        if ((stat == STAT_CROSSBOWS || stat == STAT_TURRETS) && kepRangedDodge())
            return STAT_DODGE;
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
        // partner is ignored for XP from being hit by a bolt: that is measured
        // against the shooter
        XpScope(CharStats* stats, Character* partner, const char* source)
            : stats_(NULL), partner_(NULL), source_(source), shot_(STAT_NONE), count_(0)
        {
            if (t_depth++ != 0 || !stats || !stats->me)
                return;
            if (!g_settings.limitAttributes && !g_settings.limitCombat && !g_settings.limitWeapons
                && !g_settings.limitRanged && !g_settings.logChanges)
                return;
            if (!stats->me->isPlayerCharacter())
                return;
            if (beingShot(stats->me))
            {
                partner = t_shot.partner;
                shot_ = t_shot.stat;
            }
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
                    // defending against a bolt is opposed by the skill that shot it
                    against = shot_ != STAT_NONE
                            && (isCombatSkill(ids_[i]) || isWeaponSkill(ids_[i]))
                        ? shot_ : opposingStat(ids_[i], other);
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
                        old_[i], raw, *refs_[i], theirs, cap, shot_ };
                    recordXpCall(stats_->me, record);
                }
            }
        }

    private:
        CharStats* stats_;
        Character* partner_;
        const char* source_;
        StatsEnumerated shot_;
        int count_;
        StatsEnumerated ids_[STAT_END];
        float* refs_[STAT_END];
        float old_[STAT_END];
    };

    Character* partnerOf(CharStats* stats)
    {
        Character* me = stats ? stats->me : NULL;
        if (!me || !me->isPlayerCharacter())
            return NULL;
        // whoever is being shot at, else whoever is being fought hand to hand
        Character* aim = rangedTarget(me);
        return aim ? aim : attackPartner(me);
    }

    // who the shooter was aiming at, which need not be who the bolt hit
    Character* aimOf(Character* shooter)
    {
        if (!shooter || !shooter->rangedCombat)
            return NULL;
        return shooter->rangedCombat->_getAttackTarget().getCharacter();
    }

    // the skill the shooter is using, or STAT_NONE if it is not a ranged one
    StatsEnumerated shootingStat(Character* shooter)
    {
        if (!shooter || !shooter->rangedCombat)
            return STAT_NONE;
        StatsEnumerated stat = shooter->rangedCombat->currentStat;
        return stat == STAT_CROSSBOWS || stat == STAT_TURRETS ? stat : STAT_NONE;
    }

    void logDodge(CharStats* self, Character* from, float skill, bool successful,
        bool sparring, StatsEnumerated shot, bool swing)
    {
        DodgeRecord record = { self->me->getName(), std::string(), skill, successful,
            sparring, shot, 0, 0, 0, 0, swing };
        CharStats* other = from ? from->getStats() : NULL;
        if (other)
        {
            record.from = from->getName();
            record.meleeAttack = other->getStat(STAT_MELEE_ATTACK, false);
            record.martialArts = other->getStat(STAT_MARTIALARTS, false);
            record.crossbows = other->getStat(STAT_CROSSBOWS, false);
            record.turrets = other->getStat(STAT_TURRETS, false);
        }
        recordLine(formatDodge(record));
    }

    // A dodge awarded while a hit is being processed is dodging that attacker,
    // who need not be who the dodger is fighting: a bolt, or a wide swing aimed
    // at someone else (both from KenshiExtensionPlugin's combat expansion). It
    // counts as sparring if the attacker is a player character who was aiming at
    // a player character.
    void (*xpDodgeEvent_orig)(CharStats*, float, bool);
    void xpDodgeEvent_hook(CharStats* self, float skill, bool successful)
    {
        Character* me = self ? self->me : NULL;
        bool shot = beingShot(me);
        Character* swinger = !shot && me && t_swing.victim == me ? t_swing.attacker : NULL;
        Character* from;
        Character* partner;
        if (shot)
        {
            from = t_shot.attacker;
            partner = t_shot.partner;
        }
        else if (swinger)
        {
            Character* aim = attackPartner(swinger);
            from = swinger;
            partner = swinger->isPlayerCharacter() && aim && aim->isPlayerCharacter()
                ? swinger : NULL;
        }
        else
            from = partner = partnerOf(self);

        if (g_settings.logChanges && me && me->isPlayerCharacter())
            logDodge(self, from, skill, successful,
                partner && partner != me && partner->isPlayerCharacter(),
                shot ? t_shot.stat : STAT_NONE, swinger != NULL);
        XpScope scope(self, partner, "xpDodgeEvent");
        xpDodgeEvent_orig(self, skill, successful);
    }

    HitMaterialType (*iHitYou_orig)(CombatClass*, CutDirection, Damages&, Character*);
    HitMaterialType iHitYou_hook(CombatClass* self, CutDirection dir, Damages& damage, Character* who)
    {
        Swing outer = t_swing;
        t_swing.attacker = who && who->getDataType() == CHARACTER ? who : NULL;
        t_swing.victim = self->me;
        HitMaterialType result = iHitYou_orig(self, dir, damage, who);
        t_swing = outer;
        return result;
    }

    // The start of the game's Harpoon (a bolt), which KenshiLib does not declare.
    // Layout from KenshiExtensionPlugin (GPLv3).
    struct Bolt
    {
        hand aimedAt; // set when fired
    };

    std::string nameOf(Character* who)
    {
        return who ? who->getName() : std::string();
    }

    bool (*iShotYou_orig)(Character*, Character*, Harpoon*, bool);
    bool iShotYou_hook(Character* self, Character* attacker, Harpoon* bolt, bool onPurpose)
    {
        StatsEnumerated stat = shootingStat(attacker);
        Character* boltAim = bolt ? reinterpret_cast<Bolt*>(bolt)->aimedAt.getCharacter() : NULL;
        Character* currentAim = aimOf(attacker);
        Character* aim = boltAim ? boltAim : currentAim;
        // Spar partners are enemies to each other; that decides it when there is
        // no record of the aim. Asked before the hit can change it.
        bool hostile = self && attacker && attacker->isEnemy(self, false);
        bool sparring = stat != STAT_NONE && attacker->isPlayerCharacter()
            && (aim ? aim->isPlayerCharacter() : hostile);
        if (g_settings.logChanges && self && attacker
            && (self->isPlayerCharacter() || attacker->isPlayerCharacter()))
            recordLine(formatShot(attacker->getName(), self->getName(), nameOf(boltAim),
                nameOf(currentAim), stat, onPurpose, hostile));
        Shot outer = t_shot;
        t_shot.victim = self;
        t_shot.attacker = attacker;
        t_shot.partner = sparring ? attacker : NULL;
        t_shot.stat = stat;
        bool result = iShotYou_orig(self, attacker, bolt, onPurpose);
        t_shot = outer;
        return result;
    }

    // A gunner's XP between targets goes by what they last fired at.
    void (*shoot_orig)(GunClass*, Character*, RootObject*, StatsEnumerated, const Ogre::Vector3&);
    void shoot_hook(GunClass* self, Character* me, RootObject* target, StatsEnumerated stat,
        const Ogre::Vector3& aimpos)
    {
        Character* at = target && target->getDataType() == CHARACTER
            ? static_cast<Character*>(target) : NULL;
        if (me)
        {
            noteShot(me, at);
            if (g_settings.logChanges && me->isPlayerCharacter())
                recordLine(formatFired(me->getName(), nameOf(at), stat));
        }
        shoot_orig(self, me, target, stat, aimpos);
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
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&Character::iShotYou), iShotYou_hook, &iShotYou_orig))
        ErrorLog("SparringXPLimit: could not hook iShotYou; XP from bolt hits uses the victim's target");
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&GunClass::shoot), shoot_hook, &shoot_orig))
        ErrorLog("SparringXPLimit: could not hook GunClass::shoot");
    if (KenshiLib::SUCCESS != KenshiLib::AddHook(
            KenshiLib::GetRealAddress(&CombatClass::_iHitYouAreYouHit), iHitYou_hook, &iHitYou_orig))
        ErrorLog("SparringXPLimit: could not hook _iHitYouAreYouHit; dodged swings use the dodger's target");
}
