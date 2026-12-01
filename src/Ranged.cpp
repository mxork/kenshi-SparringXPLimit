#include "Ranged.h"

#include <kenshi/Character.h>
#include <kenshi/Enums.h>
#include <kenshi/combat/RangedCombatClass.h>
#include <kenshi/util/hand.h>
// after Character.h, which these would otherwise clash with
class AI; // AI.h uses it before declaring it
// AI.h declares as a class what Character.h defines as an enum
#define CharacterMessage CharacterMessage_unused
#include <kenshi/AI/AI.h>
#undef CharacterMessage
#include <kenshi/AI/AITaskSystem.h>
#include <kenshi/CharBody.h>

#include <map>
#include <windows.h>

namespace
{
    // who each shooter last fired at; XP can arrive on more than one thread
    struct LastShots
    {
        CRITICAL_SECTION lock;
        std::map<Character*, hand> at;
        LastShots() { InitializeCriticalSection(&lock); }
    } g_lastShots;

    Character* lastShotAt(Character* shooter)
    {
        Character* target = NULL;
        EnterCriticalSection(&g_lastShots.lock);
        std::map<Character*, hand>::iterator found = g_lastShots.at.find(shooter);
        if (found != g_lastShots.at.end())
            target = found->second.getCharacter(); // NULL once the target is gone
        LeaveCriticalSection(&g_lastShots.lock);
        return target;
    }

    // at a turret now, as opposed to on the way to one
    bool onTurret(Character* who)
    {
        CharBody* body = who->getBody();
        Tasker* doing = body ? body->getCurrentAction() : NULL;
        if (!doing)
            return false;
        TaskMatch match(doing);
        return match.taskData && match.key() == USE_TURRET;
    }
}

Character* rangedTarget(Character* who)
{
    if (!who || !who->rangedCombat
        || !(who->rangedCombat->isInRangedCombatMode() || onTurret(who)))
        return NULL;
    Character* current = who->rangedCombat->_getAttackTarget().getCharacter();
    return current ? current : lastShotAt(who);
}

void noteShot(Character* shooter, Character* target)
{
    EnterCriticalSection(&g_lastShots.lock);
    if (target)
        g_lastShots.at[shooter] = target->getHandle();
    else
        g_lastShots.at.erase(shooter);
    LeaveCriticalSection(&g_lastShots.lock);
}
