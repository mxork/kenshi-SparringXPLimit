// Who a character is shooting at.
#pragma once

class Character;

// The target of a character who is in ranged combat or at a turret, else NULL.
// Between targets, this is whoever they last fired at.
Character* rangedTarget(Character* who);

// Remember a shot being fired. target is NULL if it was not at a character.
void noteShot(Character* shooter, Character* target);
