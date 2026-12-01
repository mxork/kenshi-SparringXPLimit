// Format of the testing log: one record per line, "SXL " followed by a JSON
// object. No game headers, so the format can be tested on any compiler.
// tests/check_log.py reads these; keep the two in step.
#pragma once

#include <cstdio>
#include <sstream>
#include <string>

// Stable names in StatsEnumerated order. The game's own names are for display.
static const char* const SXL_STAT_NAMES[] = {
    "none", "strength", "melee_attack", "labouring", "science", "engineering",
    "robotics", "smithing_weapon", "smithing_armour", "medic", "thieving", "turrets",
    "farming", "cooking", "hivemedic", "vet", "stealth", "athletics", "dexterity",
    "melee_defence", "weapons", "toughness", "assassination", "swimming", "perception",
    "katanas", "sabres", "hackers", "heavy_weapons", "blunt", "martial_arts",
    "mass_combat", "dodge", "survival", "polearms", "crossbows", "precision_shooting",
    "lockpicking", "smithing_bow"
};
static const int SXL_STAT_COUNT = sizeof(SXL_STAT_NAMES) / sizeof(SXL_STAT_NAMES[0]);

inline const char* statName(int stat)
{
    return stat >= 0 && stat < SXL_STAT_COUNT ? SXL_STAT_NAMES[stat] : "unknown";
}

inline std::string jsonString(const std::string& text)
{
    std::string out("\"");
    for (size_t i = 0; i < text.size(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(text[i]);
        if (c == '"' || c == '\\')
            out += '\\';
        if (c < 0x20)
        {
            char escape[8];
            std::sprintf(escape, "\\u%04x", c);
            out += escape;
        }
        else
            out += text[i];
    }
    return out + "\"";
}

// One XP call that changed one stat. before is also our side of the cap.
struct XpRecord
{
    std::string who;
    std::string partner;  // empty if the call was not treated as sparring
    const char* source;   // hooked function
    int stat;
    int against;          // partner's stat behind the cap
    bool partnerUnarmed;
    bool on;              // the limit switch for this stat
    float ratio, maxSkill;
    float before, game, kept; // game is where the stat would have gone unlimited
    float theirs, cap;
    int shot; // the shooter's stat if this is from being hit by a bolt, else 0
};

// The partner fields are only written for sparring calls.
inline std::string formatCall(const XpRecord& r)
{
    std::ostringstream out;
    out.precision(9); // enough to recover a float exactly
    out << "SXL {\"type\":\"call\",\"fn\":" << jsonString(r.source)
        << ",\"char\":" << jsonString(r.who)
        << ",\"stat\":\"" << statName(r.stat) << "\""
        << ",\"before\":" << r.before << ",\"game\":" << r.game << ",\"kept\":" << r.kept
        << ",\"on\":" << (r.on ? "true" : "false")
        << ",\"ratio\":" << r.ratio << ",\"max\":" << r.maxSkill;
    if (r.partner.empty())
        out << ",\"partner\":null";
    else
        out << ",\"partner\":" << jsonString(r.partner)
            << ",\"against\":\"" << statName(r.against) << "\""
            << ",\"unarmed\":" << (r.partnerUnarmed ? "true" : "false")
            << ",\"theirs\":" << r.theirs << ",\"cap\":" << r.cap;
    if (r.shot)
        out << ",\"shot\":\"" << statName(r.shot) << "\"";
    out << "}";
    return out.str();
}

// The settings in force for the call records that follow.
inline std::string formatSettings(bool limitAttributes, bool limitCombat, bool limitWeapons,
    bool limitRanged, bool kepRangedDodge, float ratio, float maxSkill, bool logChanges)
{
    std::ostringstream out;
    out.precision(9);
    out << std::boolalpha << "SXL {\"type\":\"settings\",\"limitAttributes\":" << limitAttributes
        << ",\"limitCombat\":" << limitCombat << ",\"limitWeapons\":" << limitWeapons
        << ",\"limitRanged\":" << limitRanged << ",\"kepRangedDodge\":" << kepRangedDodge
        << ",\"ratio\":" << ratio << ",\"max\":" << maxSkill
        << ",\"logChanges\":" << logChanges << "}";
    return out.str();
}

// One xpDodgeEvent call as the game made it, to see what it was dodging. from is
// the shooter or swinger if the call came from a hit landing, else the attack
// target; the four values are from's modified skills, for comparison with skill.
struct DodgeRecord
{
    std::string who;
    std::string from; // empty if there is none
    float skill;      // the enemy skill the game passed
    bool successful;
    bool sparring;    // whether the limit treats it as sparring
    int shot;         // the shooter's stat, or 0 if not from a shot
    float meleeAttack, martialArts, crossbows, turrets;
    bool swing; // from a melee hit being processed
};

inline std::string formatDodge(const DodgeRecord& r)
{
    std::ostringstream out;
    out.precision(9);
    out << std::boolalpha << "SXL {\"type\":\"dodge\",\"char\":" << jsonString(r.who)
        << ",\"skill\":" << r.skill << ",\"successful\":" << r.successful
        << ",\"sparring\":" << r.sparring << ",\"shot\":\"" << statName(r.shot) << "\""
        << ",\"swing\":" << r.swing;
    if (r.from.empty())
        out << ",\"from\":null";
    else
        out << ",\"from\":" << jsonString(r.from)
            << ",\"melee_attack\":" << r.meleeAttack << ",\"martial_arts\":" << r.martialArts
            << ",\"crossbows\":" << r.crossbows << ",\"turrets\":" << r.turrets;
    out << "}";
    return out.str();
}

inline std::string jsonNameOrNull(const std::string& name)
{
    return name.empty() ? std::string("null") : jsonString(name);
}

// A bolt hitting a character. aim is who it was fired at, as the bolt records
// it; current is who the shooter is targeting by the time it lands. hostile is
// whether the shooter counts who was hit as an enemy.
inline std::string formatShot(const std::string& shooter, const std::string& hit,
    const std::string& aim, const std::string& current, int stat, bool onPurpose,
    bool hostile)
{
    std::ostringstream out;
    out << std::boolalpha << "SXL {\"type\":\"shot\",\"shooter\":" << jsonString(shooter)
        << ",\"hit\":" << jsonString(hit) << ",\"aim\":" << jsonNameOrNull(aim)
        << ",\"current\":" << jsonNameOrNull(current)
        << ",\"stat\":\"" << statName(stat) << "\",\"onPurpose\":" << onPurpose
        << ",\"hostile\":" << hostile << "}";
    return out.str();
}

// A bolt being fired.
inline std::string formatFired(const std::string& shooter, const std::string& target, int stat)
{
    std::ostringstream out;
    out << "SXL {\"type\":\"fired\",\"shooter\":" << jsonString(shooter)
        << ",\"target\":" << jsonNameOrNull(target)
        << ",\"stat\":\"" << statName(stat) << "\"}";
    return out.str();
}

// A stat moved by more or less than the hooked calls account for.
inline std::string formatUnhooked(const std::string& who, int stat, double change)
{
    std::ostringstream out;
    out.precision(9);
    out << "SXL {\"type\":\"unhooked\",\"char\":" << jsonString(who)
        << ",\"stat\":\"" << statName(stat) << "\",\"change\":" << change << "}";
    return out.str();
}
